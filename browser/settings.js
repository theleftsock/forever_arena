// Storage keys and saved settings for arena.html (game.js); the settings view is arena.html#settings.
// Everything is stored in this browser's localStorage.

const STORE_KEY = 'forever-arena-v1';            // boards: { leaders, losers, round }
const SETTINGS_KEY = 'forever-arena-settings';   // settings below

const SETTINGS_DEFAULTS = {
  titleEvery: 200,  // title screen after rounds that are multiples of this; 0 = never
  countdown: 10,    // seconds on the title screen, then the same on the leaderboard screen
  leaderMax: 50,    // leaderboard keeps the top N teams by wins
  loserMax: 100,    // loser board keeps the last N losing teams
};
const BOARD_MAX_LIMIT = 1000;   // highest value either board size can be set to

function loadSettings() {
  try { return { ...SETTINGS_DEFAULTS, ...JSON.parse(localStorage.getItem(SETTINGS_KEY) || '{}') }; }
  catch { return { ...SETTINGS_DEFAULTS }; }
}

function saveSettings(s) {
  try { localStorage.setItem(SETTINGS_KEY, JSON.stringify(s)); } catch { /* storage unavailable */ }
}
