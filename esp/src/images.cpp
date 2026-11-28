#include "images.h"
#include <LittleFS.h>
#include <TFT_eSPI.h>
#include <tjpgd.h>          // core decoder from TJpg_Decoder
#include <AnimatedGIF.h>
#include "display.h"

static String current;
static bool active = false;
static AnimatedGIF* gif = nullptr;    // allocated only while a GIF plays (large decoder state)
static uint32_t nextFrameMs = 0;
static int gifX = 0, gifY = 0;        // offset that centers the GIF on the 240x240 screen

static bool endsWithCI(const String& s, const char* ext) {
  String l = s; l.toLowerCase();
  return l.endsWith(ext);
}

bool imageIsGif(const String& path) { return endsWithCI(path, ".gif"); }

bool imageAllowedName(const String& path) {
  if (!path.startsWith("/") || path.indexOf("..") >= 0) return false;
  return endsWithCI(path, ".gif") || endsWithCI(path, ".jpg") || endsWithCI(path, ".jpeg");
}

bool imageActive() { return active; }
const String& imageCurrent() { return current; }

// ---------- file callbacks for AnimatedGIF ----------
static File imgFile;
static void* fileOpen(const char* name, int32_t* size) {
  imgFile = LittleFS.open(name, "r");
  if (!imgFile) return nullptr;
  *size = imgFile.size();
  return &imgFile;
}
static void fileClose(void* handle) { if (handle) static_cast<File*>(handle)->close(); }
static int32_t fileRead(GIFFILE* f, uint8_t* buf, int32_t len) {
  File* file = static_cast<File*>(f->fHandle);
  int32_t n = min(len, f->iSize - f->iPos);
  if (n <= 0) return 0;
  n = file->read(buf, n);
  f->iPos = file->position();
  return n;
}
static int32_t fileSeek(GIFFILE* f, int32_t pos) {
  File* file = static_cast<File*>(f->fHandle);
  file->seek(pos);
  f->iPos = file->position();
  return f->iPos;
}

// ---------- JPG (tjpgd, baseline JPEG only) ----------
struct JpgCtx { File file; int ox, oy; };
static const size_t JPG_WORKSPACE = 3500;   // TJPGD_WORKSPACE_SIZE for JD_FASTDECODE 1

static size_t jpgInput(JDEC* jd, uint8_t* buf, size_t len) {
  JpgCtx* c = static_cast<JpgCtx*>(jd->device);
  if (!buf) { c->file.seek(len, SeekCur); return len; }   // skip
  return c->file.read(buf, len);
}

static int jpgOutput(JDEC* jd, void* bitmap, JRECT* r) {
  JpgCtx* c = static_cast<JpgCtx*>(jd->device);
  int x = c->ox + r->left, y = c->oy + r->top;
  int bw = r->right - r->left + 1, bh = r->bottom - r->top + 1;
  if (x >= 240 || y >= 240) return 1;
  int w = min(bw, 240 - x), h = min(bh, 240 - y);
  uint16_t* px = static_cast<uint16_t*>(bitmap);
  TFT_eSPI& tft = displayTft();
  tft.startWrite();
  for (int row = 0; row < h; row++) {   // block may be clipped on the right
    tft.setAddrWindow(x, y + row, w, 1);
    tft.pushPixels(px + row * bw, w);
  }
  tft.endWrite();
  return 1;
}

static bool showJpg(const String& path, String& err) {
  JpgCtx* c = new (std::nothrow) JpgCtx();
  uint8_t* work = (uint8_t*)malloc(JPG_WORKSPACE);
  JDEC* jd = new (std::nothrow) JDEC();
  bool ok = false;
  if (!c || !work || !jd) err = "not enough memory for the JPEG decoder";
  else if (!(c->file = LittleFS.open(path, "r"))) err = "can't open file";
  else {
    jd->swap = 1;   // big-endian RGB565, sent to the display as-is
    JRESULT r = jd_prepare(jd, jpgInput, work, JPG_WORKSPACE, c);
    if (r != JDR_OK) err = r == JDR_FMT3 ? "progressive JPEGs are not supported" : "not a readable JPEG";
    else {
      uint8_t scale = 0;   // 0..3 = 1/1, 1/2, 1/4, 1/8
      while (scale < 3 && ((jd->width >> scale) > 240 || (jd->height >> scale) > 240)) scale++;
      c->ox = max(0, (240 - (jd->width >> scale)) / 2);
      c->oy = max(0, (240 - (jd->height >> scale)) / 2);
      displayTft().fillScreen(TFT_BLACK);
      ok = jd_decomp(jd, jpgOutput, scale) == JDR_OK;
      if (!ok) err = "JPEG decode failed";
    }
    c->file.close();
  }
  delete jd; free(work); delete c;
  return ok;
}

// ---------- GIF ----------
// Draw one decoded line. Transparent pixels are skipped so earlier frames show through.
static void gifDraw(GIFDRAW* d) {
  TFT_eSPI& tft = displayTft();
  int y = gifY + d->iY + d->y;
  if (y < 0 || y >= 240) return;
  int x0 = gifX + d->iX;
  int w = min(d->iWidth, 240 - x0);
  if (w <= 0) return;
  uint8_t* src = d->pPixels;
  uint16_t* pal = d->pPalette;
  uint16_t line[240];

  if (d->ucDisposalMethod == 2) {   // restore to background color
    for (int i = 0; i < w; i++) if (src[i] == d->ucTransparent) src[i] = d->ucBackground;
  }
  tft.startWrite();
  if (!d->ucHasTransparency) {
    for (int i = 0; i < w; i++) line[i] = pal[src[i]];
    tft.setAddrWindow(x0, y, w, 1);
    tft.pushPixels(line, w);
  } else {
    int i = 0;
    while (i < w) {
      while (i < w && src[i] == d->ucTransparent) i++;
      int start = i, n = 0;
      while (i < w && src[i] != d->ucTransparent) line[n++] = pal[src[i++]];
      if (n) { tft.setAddrWindow(x0 + start, y, n, 1); tft.pushPixels(line, n); }
    }
  }
  tft.endWrite();
}

static void stopGif() {
  if (!gif) return;
  gif->close();
  delete gif;
  gif = nullptr;
}

static bool showGif(const String& path, String& err) {
  gif = new (std::nothrow) AnimatedGIF();
  if (!gif) { err = "not enough memory for the GIF decoder"; return false; }
  gif->begin(BIG_ENDIAN_PIXELS);
  if (!gif->open(path.c_str(), fileOpen, fileClose, fileRead, fileSeek, gifDraw)) {
    err = "not a readable GIF";
    stopGif();
    return false;
  }
  gifX = max(0, (240 - gif->getCanvasWidth()) / 2);
  gifY = max(0, (240 - gif->getCanvasHeight()) / 2);
  displayTft().fillScreen(TFT_BLACK);
  nextFrameMs = 0;
  return true;
}

// ---------- public ----------
bool imageShow(const String& path, String& err) {
  if (!imageAllowedName(path)) { err = "only .gif, .jpg and .jpeg files"; return false; }
  if (!LittleFS.exists(path)) { err = "file not found"; return false; }
  imageStop();
  displayReleaseStrip();   // free heap for the decoders
  bool ok = imageIsGif(path) ? showGif(path, err) : showJpg(path, err);
  if (!ok) { displayAcquireStrip(); return false; }
  current = path;
  active = true;
  return true;
}

void imageStop() {
  stopGif();
  if (active) displayAcquireStrip();
  active = false;
  current = "";
}

void imageLoop() {
  if (!active || !gif || (int32_t)(millis() - nextFrameMs) < 0) return;   // wrap-safe (millis wraps at 49.7 days)
  int delayMs = 0;
  int r = gif->playFrame(false, &delayMs);
  if (r < 0) { imageStop(); return; }
  if (r == 0) gif->reset();   // loop forever
  nextFrameMs = millis() + max(20, delayMs);
}
