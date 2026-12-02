// Storage keys and saved settings for arena.html (game.js); the settings view is arena.html#settings.
// Everything is stored in this browser's localStorage.

const STORE_KEY = 'forever-arena-v1';            // boards: { leaders, losers, round }
const SETTINGS_KEY = 'forever-arena-settings';   // settings below

const SETTINGS_DEFAULTS = {
  titleEvery: 50,   // title screen after rounds that are multiples of this; 0 = never
  countdown: 15,    // seconds on the title screen, then the same on the leaderboard screen
};

function loadSettings() {
  try { return { ...SETTINGS_DEFAULTS, ...JSON.parse(localStorage.getItem(SETTINGS_KEY) || '{}') }; }
  catch { return { ...SETTINGS_DEFAULTS }; }
}

function saveSettings(s) {
  try { localStorage.setItem(SETTINGS_KEY, JSON.stringify(s)); } catch { /* storage unavailable */ }
}
