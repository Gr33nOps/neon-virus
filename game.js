(() => {
  'use strict';

  const WINDOW_WIDTH = 800;
  const WINDOW_HEIGHT = 600;
  const BLOCK_SIZE = 20;

  const PLAY_MIN_X = BLOCK_SIZE;
  const PLAY_MAX_X = WINDOW_WIDTH - BLOCK_SIZE;
  const PLAY_MIN_Y = BLOCK_SIZE + 40;
  const PLAY_MAX_Y = WINDOW_HEIGHT - BLOCK_SIZE;

  const GRID_COLS = (PLAY_MAX_X - PLAY_MIN_X) / BLOCK_SIZE;
  const GRID_ROWS = (PLAY_MAX_Y - PLAY_MIN_Y) / BLOCK_SIZE;
  const MAX_CELLS = GRID_COLS * GRID_ROWS;

  const BASE_STEP_DELAY = 0.115;
  const MIN_STEP_DELAY = 0.068;
  const DNA_LIFETIME_SEC = 9.0;

  const SCORE_ENERGY = 10;
  const SCORE_DNA = 50;
  const HIGHSCORE_KEY = 'neon_virus_highscore_v1';

  const GameState = {
    LOADING: 'LOADING',
    MENU: 'MENU',
    PLAYING: 'PLAYING',
    PAUSE: 'PAUSE',
    GAME_OVER: 'GAME_OVER',
    WIN: 'WIN'
  };

  const canvas = document.getElementById('gameCanvas');
  const ctx = canvas.getContext('2d');

  // Sprites
  const sprites = {};
  const SPRITE_FILES = {
    virusHead: './assets/sprites/virus_head.png',
    virusBodyCell: './assets/sprites/virus_body_cell.png',
    virusBodyLink: './assets/sprites/virus_body_link.png',
    virusTail: './assets/sprites/virus_tail.png',
    foodEnergy0: './assets/sprites/food_energy_0.png',
    foodEnergy1: './assets/sprites/food_energy_1.png',
    foodEnergy2: './assets/sprites/food_energy_2.png',
    foodEnergy3: './assets/sprites/food_energy_3.png',
    foodDna0: './assets/sprites/food_dna_0.png',
    foodDna1: './assets/sprites/food_dna_1.png',
    foodDna2: './assets/sprites/food_dna_2.png',
    foodDna3: './assets/sprites/food_dna_3.png',
    bgCyberLab: './assets/sprites/bg_cyber_lab.png',
    bgMenu: './assets/sprites/bg_menu.png'
  };

  // Cyberpunk + Tron Audio Engine (Web Audio API: SFX + Seamless Looping BGM)
  const AUDIO_FILES = {
    turn: './assets/audio/sfx_turn.wav',
    energy: './assets/audio/sfx_energy.wav',
    dna: './assets/audio/sfx_dna.wav',
    dnaSpawn: './assets/audio/sfx_dna_spawn.wav',
    gameOver: './assets/audio/sfx_gameover.wav',
    win: './assets/audio/sfx_win.wav',
    bgm: './assets/audio/bgm_cyber_lab.wav'
  };
  const SFX_VOLUMES = {
    turn: 0.42,
    energy: 0.72,
    dna: 0.80,
    dnaSpawn: 0.58,
    gameOver: 0.78,
    win: 0.78
  };

  const rawAudioBytes = {};
  const soundBuffers = {};
  let audioCtx = null;
  let bgmSource = null;
  let bgmGain = null;

  function ensureAudioContext() {
    if (!audioCtx) {
      const AC = window.AudioContext || window.webkitAudioContext;
      if (AC) audioCtx = new AC();
    }
    if (audioCtx && audioCtx.state === 'suspended') {
      audioCtx.resume().catch(() => {});
    }
    if (audioCtx) {
      for (const [key, buf] of Object.entries(rawAudioBytes)) {
        if (!soundBuffers[key] && buf) {
          soundBuffers[key] = 'decoding';
          audioCtx.decodeAudioData(buf.slice(0))
            .then((decoded) => {
              soundBuffers[key] = decoded;
              if (key === 'bgm') startBgmIfReady();
            })
            .catch(() => { soundBuffers[key] = null; });
        }
      }
      startBgmIfReady();
    }
  }

  function startBgmIfReady() {
    if (!audioCtx || bgmSource) return;
    const buf = soundBuffers.bgm;
    if (!buf || buf === 'decoding') return;
    try {
      bgmGain = audioCtx.createGain();
      bgmGain.gain.value = targetBgmVolume();
      bgmGain.connect(audioCtx.destination);

      bgmSource = audioCtx.createBufferSource();
      bgmSource.buffer = buf;
      bgmSource.loop = true;
      bgmSource.connect(bgmGain);
      bgmSource.start(0);
    } catch {}
  }

  function targetBgmVolume() {
    if (game.muted) return 0;
    return game.state === GameState.PLAYING ? 0.32 : 0.14;
  }

  function updateMusicVolume() {
    if (!audioCtx || !bgmGain) return;
    try {
      bgmGain.gain.setTargetAtTime(targetBgmVolume(), audioCtx.currentTime, 0.08);
    } catch {
      bgmGain.gain.value = targetBgmVolume();
    }
  }

  function playSound(name) {
    if (game.muted) return;
    ensureAudioContext();
    if (!audioCtx) return;
    const decoded = soundBuffers[name];
    if (!decoded || decoded === 'decoding') return;
    try {
      const src = audioCtx.createBufferSource();
      src.buffer = decoded;
      const gain = audioCtx.createGain();
      gain.gain.value = SFX_VOLUMES[name] ?? 0.7;
      src.connect(gain);
      gain.connect(audioCtx.destination);
      src.start(0);
    } catch {}
  }

  async function loadAllAssets() {
    const imgPromises = Object.entries(SPRITE_FILES).map(([key, url]) =>
      new Promise((resolve) => {
        const img = new Image();
        img.onload = () => { sprites[key] = img; resolve(); };
        img.onerror = () => resolve();
        img.src = url;
      })
    );
    const audioPromises = Object.entries(AUDIO_FILES).map(([key, url]) =>
      fetch(url)
        .then((r) => (r.ok ? r.arrayBuffer() : null))
        .then((ab) => { if (ab) rawAudioBytes[key] = ab; })
        .catch(() => {})
    );
    const fontPromise = (document.fonts && document.fonts.load)
      ? document.fonts.load('32px SquareGame').catch(() => {})
      : Promise.resolve();

    await Promise.all([...imgPromises, ...audioPromises, fontPromise]);
  }

  // State
  const game = {
    state: GameState.LOADING,
    stepTimer: 0,
    animTime: 0,
    energyEatenCount: 0,
    highscore: 0,
    muted: false,
    snake: {
      segments: [],
      inputQueue: [],
      dir: { x: 0, y: 0 },
      facing: { x: 1, y: 0 },
      pendingGrowth: 0,
      score: 0
    },
    food: { x: -100, y: -100, active: false },
    dna: { x: -100, y: -100, active: false, timeRemaining: 0 }
  };

  function setState(nextState) {
    game.state = nextState;
    updateMusicVolume();
  }

  function loadHighscore() {
    try {
      const v = parseInt(localStorage.getItem(HIGHSCORE_KEY) || '0', 10);
      game.highscore = Number.isFinite(v) && v > 0 ? v : 0;
    } catch { game.highscore = 0; }
  }

  function syncHighscore() {
    if (game.snake.score > game.highscore) {
      game.highscore = game.snake.score;
      try { localStorage.setItem(HIGHSCORE_KEY, String(game.highscore)); } catch {}
    }
  }

  function snakeIsMoving() {
    return game.snake.dir.x !== 0 || game.snake.dir.y !== 0;
  }

  function snakeOccupies(x, y) {
    return game.snake.segments.some((s) => s.x === x && s.y === y);
  }

  function pickRandomFreeCell(avoidX, avoidY) {
    const free = [];
    for (let col = 0; col < GRID_COLS; col++) {
      for (let row = 0; row < GRID_ROWS; row++) {
        const x = PLAY_MIN_X + col * BLOCK_SIZE;
        const y = PLAY_MIN_Y + row * BLOCK_SIZE;
        if (x === avoidX && y === avoidY) continue;
        if (!snakeOccupies(x, y)) free.push({ x, y });
      }
    }
    return free.length ? free[Math.floor(Math.random() * free.length)] : null;
  }

  function spawnFood() {
    const pos = pickRandomFreeCell(game.dna.x, game.dna.y);
    if (!pos) { game.food.active = false; return false; }
    game.food.x = pos.x; game.food.y = pos.y; game.food.active = true;
    return true;
  }

  function spawnDNA() {
    const pos = pickRandomFreeCell(game.food.x, game.food.y);
    if (!pos) { deactivateDNA(); return false; }
    game.dna.x = pos.x; game.dna.y = pos.y; game.dna.active = true;
    game.dna.timeRemaining = DNA_LIFETIME_SEC;
    return true;
  }

  function deactivateDNA() {
    game.dna.active = false;
    game.dna.timeRemaining = 0;
    game.dna.x = -100; game.dna.y = -100;
  }

  function resetRound() {
    const startX = PLAY_MIN_X + Math.floor(GRID_COLS / 2) * BLOCK_SIZE;
    const startY = PLAY_MIN_Y + Math.floor(GRID_ROWS / 2) * BLOCK_SIZE;
    game.snake.segments = [
      { x: startX, y: startY },
      { x: startX - BLOCK_SIZE, y: startY },
      { x: startX - 2 * BLOCK_SIZE, y: startY }
    ];
    game.snake.inputQueue = [];
    game.snake.dir = { x: 0, y: 0 };
    game.snake.facing = { x: 1, y: 0 };
    game.snake.pendingGrowth = 0;
    game.snake.score = 0;

    deactivateDNA();
    spawnFood();
    game.energyEatenCount = 0;
    game.stepTimer = 0;
  }

  function currentStepDelay() {
    return Math.max(MIN_STEP_DELAY, BASE_STEP_DELAY - game.snake.score * 0.000045);
  }

  function queueDirection(dx, dy) {
    const s = game.snake;
    if (s.inputQueue.length >= 2) return false;
    const ref = s.inputQueue.length === 0
      ? (snakeIsMoving() ? s.dir : s.facing)
      : s.inputQueue[s.inputQueue.length - 1];

    if (dx === ref.x && dy === ref.y) {
      if (!snakeIsMoving() && s.inputQueue.length === 0 && dx === s.facing.x && dy === s.facing.y) {
        s.inputQueue.push({ x: dx, y: dy });
        return true;
      }
      return false;
    }
    if (ref.x === -dx && ref.y === -dy) return false;
    if (s.inputQueue.length === 0 && s.segments.length > 1) {
      if (s.segments[0].x + dx * BLOCK_SIZE === s.segments[1].x &&
          s.segments[0].y + dy * BLOCK_SIZE === s.segments[1].y) return false;
    }
    s.inputQueue.push({ x: dx, y: dy });
    return true;
  }

  function triggerDirectionInput(dx, dy) {
    ensureAudioContext();
    if (game.state === GameState.MENU) {
      resetRound();
      setState(GameState.PLAYING);
    }
    if (game.state !== GameState.PLAYING) return;
    const wasIdle = !snakeIsMoving();
    if (queueDirection(dx, dy)) {
      playSound('turn');
      if (wasIdle) game.stepTimer = currentStepDelay();
    }
  }

  function stepSnake() {
    const s = game.snake;
    let nextDir = s.dir;
    if (s.inputQueue.length > 0) {
      nextDir = s.inputQueue.shift();
    }
    if (nextDir.x === 0 && nextDir.y === 0) return 'IDLE';

    s.facing = nextDir;
    const nx = s.segments[0].x + nextDir.x * BLOCK_SIZE;
    const ny = s.segments[0].y + nextDir.y * BLOCK_SIZE;

    if (nx < PLAY_MIN_X || nx >= PLAY_MAX_X || ny < PLAY_MIN_Y || ny >= PLAY_MAX_Y) {
      return 'COLLIDED';
    }

    const checkCount = s.pendingGrowth > 0 ? s.segments.length : s.segments.length - 1;
    for (let i = 0; i < checkCount; i++) {
      if (s.segments[i].x === nx && s.segments[i].y === ny) return 'COLLIDED';
    }

    s.dir = nextDir;
    const prevTail = { ...s.segments[s.segments.length - 1] };
    for (let i = s.segments.length - 1; i > 0; i--) {
      s.segments[i].x = s.segments[i - 1].x;
      s.segments[i].y = s.segments[i - 1].y;
    }
    s.segments[0].x = nx;
    s.segments[0].y = ny;

    if (s.pendingGrowth > 0 && s.segments.length < MAX_CELLS) {
      s.segments.push(prevTail);
      s.pendingGrowth--;
    }
    return 'MOVED';
  }

  function checkFoodCollisions() {
    const head = game.snake.segments[0];
    if (game.food.active && head.x === game.food.x && head.y === game.food.y) {
      game.snake.pendingGrowth += 1;
      game.snake.score += SCORE_ENERGY;
      syncHighscore();
      game.energyEatenCount++;
      playSound('energy');

      if (!spawnFood()) {
        syncHighscore();
        playSound('win');
        setState(GameState.WIN);
        return;
      }
      if (!game.dna.active &&
          (game.energyEatenCount === 2 || (game.energyEatenCount > 2 && (game.energyEatenCount - 2) % 4 === 0))) {
        if (spawnDNA()) playSound('dnaSpawn');
      }
    }

    if (game.dna.active && head.x === game.dna.x && head.y === game.dna.y) {
      game.snake.pendingGrowth += 2;
      game.snake.score += SCORE_DNA;
      syncHighscore();
      deactivateDNA();
      playSound('dna');
    }

    if (game.snake.segments.length >= MAX_CELLS) {
      syncHighscore();
      playSound('win');
      setState(GameState.WIN);
    }
  }

  function update(dt) {
    game.animTime += dt;
    if (game.state !== GameState.PLAYING) return;

    if (game.dna.active) {
      game.dna.timeRemaining -= dt;
      if (game.dna.timeRemaining <= 0) deactivateDNA();
    }

    game.stepTimer += dt;
    const delay = currentStepDelay();
    if (game.stepTimer >= delay) {
      game.stepTimer -= delay;
      const res = stepSnake();
      if (res === 'COLLIDED') {
        syncHighscore();
        playSound('gameOver');
        setState(GameState.GAME_OVER);
      } else if (res === 'MOVED') {
        checkFoodCollisions();
      }
    }
  }

  // Rendering
  function drawSprite(img, cx, cy, size, rot = 0) {
    if (!img) return;
    ctx.save();
    ctx.translate(cx, cy);
    if (rot !== 0) ctx.rotate(rot);
    ctx.drawImage(img, -size * 0.5, -size * 0.5, size, size);
    ctx.restore();
  }

  function drawText(text, size, color, x, y, align = 'center') {
    ctx.save();
    ctx.font = `${size}px SquareGame, Consolas, monospace`;
    ctx.textAlign = align;
    ctx.textBaseline = 'middle';
    ctx.fillStyle = color;
    ctx.fillText(text, x, y);
    ctx.restore();
  }

  function renderMenu() {
    if (sprites.bgMenu) ctx.drawImage(sprites.bgMenu, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    drawText('NEON VIRUS', 88, '#00e5ff', 400, 195);
    drawText('[ENTER] START', 40, '#00ff99', 400, 365);
    drawText('CLICK OR PRESS ENTER', 20, '#7893b0', 400, 425);
  }

  function renderGameScene() {
    if (sprites.bgCyberLab) ctx.drawImage(sprites.bgCyberLab, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

    const half = BLOCK_SIZE * 0.5;
    if (game.food.active) {
      const f = Math.floor(game.animTime * 8) % 4;
      drawSprite(sprites['foodEnergy' + f], game.food.x + half, game.food.y + half, 24);
    }
    if (game.dna.active) {
      const blink = game.dna.timeRemaining < 2.0 && (Math.floor(game.animTime * 12) % 2 === 0);
      if (!blink) {
        const f = Math.floor(game.animTime * 7) % 4;
        drawSprite(sprites['foodDna' + f], game.dna.x + half, game.dna.y + half, 26);
      }
    }

    const segs = game.snake.segments;
    for (let i = 1; i < segs.length; i++) {
      const dx = segs[i - 1].x - segs[i].x;
      const dy = segs[i - 1].y - segs[i].y;
      if (dx === 0 && dy === 0) continue;
      drawSprite(
        sprites.virusBodyLink,
        (segs[i - 1].x + segs[i].x) * 0.5 + half,
        (segs[i - 1].y + segs[i].y) * 0.5 + half,
        20,
        Math.atan2(dy, dx)
      );
    }
    for (let i = segs.length - 1; i >= 1; i--) {
      const img = (i === segs.length - 1) ? sprites.virusTail : sprites.virusBodyCell;
      drawSprite(img, segs[i].x + half, segs[i].y + half, 20);
    }
    drawSprite(
      sprites.virusHead,
      segs[0].x + half,
      segs[0].y + half,
      22,
      Math.atan2(game.snake.facing.y, game.snake.facing.x)
    );

    drawText('Score: ' + game.snake.score, 26, '#00ff99', 24, 30, 'left');
    if (game.dna.active) {
      const ratio = Math.max(0, game.dna.timeRemaining / DNA_LIFETIME_SEC);
      ctx.fillStyle = '#0f192d';
      ctx.fillRect(310, 25, 180, 10);
      ctx.fillStyle = '#ff2ec4';
      ctx.fillRect(310, 25, 180 * ratio, 10);
    } else {
      drawText('Best: ' + game.highscore, 26, '#00e5ff', 400, 30, 'center');
    }
    drawText('[ESC] Pause', 26, '#a0bed7', 776, 30, 'right');
  }

  function drawOverlayBox(title, titleColor, hint, showScores) {
    ctx.fillStyle = 'rgba(4, 8, 16, 0.72)';
    ctx.fillRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

    const bw = 420, bh = showScores ? 280 : 190;
    const bx = 400 - bw * 0.5, by = 310 - bh * 0.5;
    ctx.fillStyle = 'rgba(8, 14, 28, 0.95)';
    ctx.strokeStyle = '#00e5ff';
    ctx.lineWidth = 2;
    ctx.fillRect(bx, by, bw, bh);
    ctx.strokeRect(bx, by, bw, bh);

    drawText(title, 56, titleColor, 400, showScores ? 220 : 265);
    if (showScores) {
      drawText('Score: ' + game.snake.score, 32, '#00ff99', 400, 290);
      drawText('Best: ' + game.highscore, 32, '#ffb800', 400, 336);
      drawText(hint, 22, '#c8e1f0', 400, 405);
    } else {
      drawText(hint, 24, '#c8e1f0', 400, 345);
    }
  }

  function render() {
    ctx.fillStyle = '#060a14';
    ctx.fillRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

    switch (game.state) {
      case GameState.LOADING:
        drawText('Loading...', 28, '#00e5ff', 400, 300);
        break;
      case GameState.MENU:
        renderMenu();
        break;
      case GameState.PLAYING:
        renderGameScene();
        break;
      case GameState.PAUSE:
        renderGameScene();
        drawOverlayBox('PAUSED', '#ffb800', '[ESC] Resume   [Space] Menu', false);
        break;
      case GameState.WIN:
        renderGameScene();
        drawOverlayBox('YOU WIN!', '#00ff99', '[Enter] Play Again   [Space] Menu', true);
        break;
      case GameState.GAME_OVER:
        renderGameScene();
        drawOverlayBox('GAME OVER', '#ff2ec4', '[Enter] Play Again   [Space] Menu', true);
        break;
    }
  }

  // Input
  window.addEventListener('keydown', (e) => {
    const key = e.key;
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', ' '].includes(key)) e.preventDefault();
    ensureAudioContext();

    if (key === 'm' || key === 'M') {
      game.muted = !game.muted;
      updateMusicVolume();
      return;
    }

    if (game.state === GameState.MENU) {
      if (key === 'Enter' || key === ' ') { resetRound(); setState(GameState.PLAYING); }
      else if (key === 'ArrowUp' || key === 'w' || key === 'W') triggerDirectionInput(0, -1);
      else if (key === 'ArrowDown' || key === 's' || key === 'S') triggerDirectionInput(0, 1);
      else if (key === 'ArrowRight' || key === 'd' || key === 'D') triggerDirectionInput(1, 0);
      return;
    }

    if (game.state === GameState.PLAYING) {
      if (key === 'Escape' || key === 'p' || key === 'P') setState(GameState.PAUSE);
      else if (key === 'ArrowUp' || key === 'w' || key === 'W') triggerDirectionInput(0, -1);
      else if (key === 'ArrowDown' || key === 's' || key === 'S') triggerDirectionInput(0, 1);
      else if (key === 'ArrowLeft' || key === 'a' || key === 'A') triggerDirectionInput(-1, 0);
      else if (key === 'ArrowRight' || key === 'd' || key === 'D') triggerDirectionInput(1, 0);
      return;
    }

    if (game.state === GameState.PAUSE) {
      if (key === 'Escape' || key === 'p' || key === 'P') setState(GameState.PLAYING);
      else if (key === ' ') { resetRound(); setState(GameState.MENU); }
      return;
    }

    if (game.state === GameState.GAME_OVER || game.state === GameState.WIN) {
      if (key === 'Enter') { resetRound(); setState(GameState.PLAYING); }
      else if (key === ' ' || key === 'Escape') { resetRound(); setState(GameState.MENU); }
    }
  });

  canvas.addEventListener('click', () => {
    ensureAudioContext();
    if (game.state === GameState.MENU || game.state === GameState.GAME_OVER || game.state === GameState.WIN) {
      resetRound();
      setState(GameState.PLAYING);
    } else if (game.state === GameState.PAUSE) {
      setState(GameState.PLAYING);
    }
  });

  let touchStart = null;
  canvas.addEventListener('touchstart', (e) => {
    ensureAudioContext();
    if (e.touches.length > 0) touchStart = { x: e.touches[0].clientX, y: e.touches[0].clientY };
  }, { passive: true });
  canvas.addEventListener('touchend', (e) => {
    if (!touchStart || e.changedTouches.length === 0) return;
    const dx = e.changedTouches[0].clientX - touchStart.x;
    const dy = e.changedTouches[0].clientY - touchStart.y;
    touchStart = null;
    if (Math.hypot(dx, dy) < 22) return;
    if (Math.abs(dx) > Math.abs(dy)) triggerDirectionInput(dx > 0 ? 1 : -1, 0);
    else triggerDirectionInput(0, dy > 0 ? 1 : -1);
  }, { passive: true });

  const DIR_MAP = { up: [0, -1], down: [0, 1], left: [-1, 0], right: [1, 0] };
  document.querySelectorAll('.dpad-btn').forEach((btn) => {
    btn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      const d = DIR_MAP[btn.dataset.dir];
      if (d) triggerDirectionInput(d[0], d[1]);
    });
  });

  window.addEventListener('blur', () => {
    if (game.state === GameState.PLAYING) setState(GameState.PAUSE);
  });
  document.addEventListener('visibilitychange', () => {
    if (document.hidden && game.state === GameState.PLAYING) setState(GameState.PAUSE);
  });

  let lastTs = 0;
  function loop(ts) {
    if (!lastTs) lastTs = ts;
    const dt = Math.min(0.15, Math.max(0, (ts - lastTs) / 1000));
    lastTs = ts;
    update(dt);
    render();
    requestAnimationFrame(loop);
  }

  loadHighscore();
  requestAnimationFrame(loop);
  loadAllAssets().then(() => {
    resetRound();
    setState(GameState.MENU);
  });
})();
