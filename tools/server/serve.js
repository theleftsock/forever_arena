#!/usr/bin/env node
// Local server for the browser game with permanent board storage.
//   node tools/server/serve.js [port]      (default port 8080)
// Serves browser/ at http://localhost:<port>/ and keeps the leaderboard, loser board and
// round count in data/boards.json (git-ignored):
//   GET /api/boards  -> the saved JSON, or 204 (empty) if nothing is saved yet
//   PUT /api/boards  -> replaces it (written to a temp file, then renamed). The file has a
//                       revision number "rev". The body carries baseRev (the revision the
//                       window last saw) and force. If baseRev is not the current revision and
//                       force is false, nothing is written and the reply is 409 with the
//                       current file, so a window with old boards can't overwrite newer ones.
//                       Otherwise the reply is 200 {"rev": new revision}.
// FA_DATA_DIR=<dir> keeps boards.json somewhere else. No dependencies; Node 16 or newer.
const http = require('http');
const fs = require('fs');
const path = require('path');

const ROOT = path.resolve(__dirname, '../..');
const WEB = path.join(ROOT, 'browser');
const DATA_DIR = process.env.FA_DATA_DIR ? path.resolve(process.env.FA_DATA_DIR) : path.join(ROOT, 'data');
const BOARDS = path.join(DATA_DIR, 'boards.json');
const PORT = +process.argv[2] || 8080;
const MAX_BODY = 4 * 1024 * 1024;
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8', '.json': 'application/json', '.png': 'image/png', '.svg': 'image/svg+xml' };

function send(res, code, body, type = 'text/plain; charset=utf-8') {
  res.writeHead(code, { 'Content-Type': type, 'Cache-Control': 'no-store' });
  res.end(body);
}

function handleBoards(req, res) {
  if (req.method === 'GET') {
    fs.readFile(BOARDS, (err, buf) => (err ? send(res, 204, '') : send(res, 200, buf, TYPES['.json'])));
    return;
  }
  if (req.method !== 'PUT') return send(res, 405, 'GET or PUT');
  const chunks = []; let size = 0;
  req.on('data', c => {
    size += c.length;
    if (size > MAX_BODY) { send(res, 413, 'too large'); req.destroy(); } else chunks.push(c);
  });
  req.on('end', () => {
    if (res.writableEnded) return;
    const text = Buffer.concat(chunks).toString('utf8');
    let d;
    try { d = JSON.parse(text); } catch { return send(res, 400, 'bad JSON'); }
    if (!d || !Array.isArray(d.leaders) || !Array.isArray(d.losers)) return send(res, 400, 'needs leaders and losers arrays');
    let cur = null;
    try { cur = JSON.parse(fs.readFileSync(BOARDS, 'utf8')); } catch { /* no file yet */ }
    const curRev = (cur && cur.rev) || 0;
    if (cur && !d.force && d.baseRev !== curRev) return send(res, 409, JSON.stringify(cur), TYPES['.json']);
    const { baseRev, force, ...data } = d;
    data.rev = curRev + 1;
    try {
      fs.mkdirSync(DATA_DIR, { recursive: true });
      const tmp = BOARDS + '.tmp';
      fs.writeFileSync(tmp, JSON.stringify(data, null, 1));   // sync: no other request runs between read and rename
      fs.renameSync(tmp, BOARDS);
    } catch (err) { return send(res, 500, String(err)); }
    send(res, 200, JSON.stringify({ rev: data.rev }), TYPES['.json']);
  });
}

http.createServer((req, res) => {
  const url = new URL(req.url, 'http://localhost');
  if (url.pathname === '/api/boards') return handleBoards(req, res);
  if (req.method !== 'GET' && req.method !== 'HEAD') return send(res, 405, 'GET only');
  let p = decodeURIComponent(url.pathname);
  if (p.endsWith('/')) p += 'index.html';
  const file = path.join(WEB, path.normalize(p));
  if (!file.startsWith(WEB + path.sep)) return send(res, 403, 'forbidden');
  fs.readFile(file, (err, buf) => (err ? send(res, 404, 'not found')
    : send(res, 200, buf, TYPES[path.extname(file)] || 'application/octet-stream')));
}).on('error', err => {
  if (err.code === 'EADDRINUSE') {
    console.error(`Port ${PORT} is already in use, probably by a Forever Arena server started earlier.\n` +
      `Stop that one with Ctrl+C in its window, or: kill $(lsof -t -iTCP:${PORT} -sTCP:LISTEN)\n` +
      `Or use another port: node tools/server/serve.js ${PORT + 1}`);
    process.exit(1);
  }
  throw err;
}).listen(PORT, '127.0.0.1', () => {
  console.log(`Forever Arena: http://localhost:${PORT}/  (boards: ${path.relative(ROOT, BOARDS)})`);
});
