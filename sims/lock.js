// SmartDoorLock.ino: five seconds open, five wrong cards pause scanning for a minute.
const UNLOCK_MS = 5000, MAX_WRONG = 5, LOCKOUT_MS = 60000, LOG_SIZE = 10;
const CARDS = { '921A56CD': 'Example card 1', ABCDEF12: 'Example card 2' };

export default {
  speed: 1,
  note: 'This one runs in real time. Tap a wrong card five times in a row to see it lock out.',
  controls: [
    { type: 'buttons', id: 'tap', label: 'Tap a card', items: [['921A56CD', 'Known card 1'], ['ABCDEF12', 'Known card 2'], ['5E07B1C4', 'Unknown card']] },
    { type: 'switch', id: 'reader', label: 'Card reader connected', value: true },
  ],
  create: () => ({ unlockedAt: null, lockedOutAt: null, wrong: 0, log: [], buzzer: 0, now: 0 }),
  step(s, c, dt, now) {
    s.now = now;
    if (s.unlockedAt !== null && now - s.unlockedAt >= UNLOCK_MS) s.unlockedAt = null;
    if (s.lockedOutAt !== null && now - s.lockedOutAt >= LOCKOUT_MS) s.lockedOutAt = null;
  },
  act: {
    tap(s, c, uid, now) {
      if (!c.reader || s.unlockedAt !== null || s.lockedOutAt !== null) return;
      const name = CARDS[uid];
      const when = new Date().toLocaleString('en-GB', { day: '2-digit', month: 'short', hour: '2-digit', minute: '2-digit', second: '2-digit' });
      s.log = [{ when, who: name || uid, granted: Boolean(name) }, ...s.log].slice(0, LOG_SIZE);
      s.buzzer = now + (name ? 240 : 500);
      if (name) { s.wrong = 0; s.unlockedAt = now; }
      else if (++s.wrong >= MAX_WRONG) { s.wrong = 0; s.lockedOutAt = now; }
    },
  },
  get: {
    '/api/state': (s, c) => ({
      unlocked: s.unlockedAt !== null, reader: c.reader,
      lockedOut: s.lockedOutAt === null ? 0 : Math.floor((LOCKOUT_MS - (s.now - s.lockedOutAt)) / 1000) + 1, log: s.log,
    }),
  },
  outputs: (s) => [['Latch', s.unlockedAt !== null ? 'open' : 'closed'], ['Buzzer', s.now < s.buzzer]],
};
