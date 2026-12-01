(function () {
  "use strict";

  const CELL_EMPTY = 0;
  const CELL_WALL = 1;
  const CELL_START = 2;
  const CELL_GOAL = 3;
  const CELL_OPEN = 4;
  const CELL_CLOSED = 5;
  const CELL_PATH = 6;

  const SEARCH_IDLE = 0;
  const SEARCH_IN_PROGRESS = 1;
  const SEARCH_FOUND = 2;
  const SEARCH_EXHAUSTED = 3;

  const ALG_ASTAR = 0;
  const ALG_GREEDY_BFS = 2;

  const ALG_NAMES = ["A*", "Dijkstra", "Greedy BFS", "BFS", "DFS"];
  const HEUR_NAMES = ["Manhattan", "Euclidean"];
  const MAZE_NAMES = ["Prim's", "Kruskal's", "Rec Division", "Open Grid"];
  const SPEED_NAMES = ["Instant", "Fast", "Normal", "Slow", "Crawl"];
  const SPEED_DELAY_MS = [0, 0, 25, 75, 180];
  const SPEED_STEPS_PER_TICK = [0, 4, 1, 1, 1];
  const SPEED_INSTANT = 0;

  const ALG_INFO = [
    "A* Search balances path cost g(n) and heuristic estimate h(n). With an admissible heuristic on a uniform grid, it guarantees a shortest path while expanding fewer cells than Dijkstra.",
    "Dijkstra's Algorithm expands the lowest-cost frontier cell using g(n) alone. It guarantees a shortest path on weighted or uniform grids without needing a heuristic.",
    "Greedy Best-First Search expands the cell that looks closest to the goal using h(n) only. It is fast in open spaces but can take detours and is not guaranteed optimal.",
    "Breadth-First Search explores neighbors layer by layer in a FIFO queue. On an unweighted 4-neighbor grid, it guarantees a shortest path by step count.",
    "Depth-First Search explores each branch as far as possible using LIFO order, shuffling neighbor order at each step to avoid directional bias. It does not guarantee a shortest path."
  ];

  const HEUR_INFO = [
    "Manhattan (|dx| + |dy|) is exact for 4-directional movement and admissible.",
    "Euclidean (sqrt(dx^2 + dy^2)) is the straight-line distance and admissible."
  ];

  const MAZE_INFO = [
    "Randomized Prim's grows a spanning tree outward from a seed cell, creating many short dead ends.",
    "Randomized Kruskal's merges disjoint sets across shuffled walls, producing balanced branching corridors.",
    "Recursive Division splits chambers with walls and single-cell passages, creating long straight hallways.",
    "Open Grid clears all interior walls so you can draw custom obstacles or compare open-space search behavior."
  ];

  const PALETTE_DEFAULT = {
    [CELL_EMPTY]: "#181c26",
    [CELL_WALL]: "#373c48",
    [CELL_START]: "#28dc5a",
    [CELL_GOAL]: "#eb3737",
    [CELL_OPEN]: "#28d2eb",
    [CELL_CLOSED]: "#f09b23",
    [CELL_PATH]: "#ffeb32",
    gridLine: "#262a36",
    cursorNormal: "#ffffff",
    cursorStart: "#28dc5a",
    cursorGoal: "#eb3737",
  };

  const PALETTE_SYMBOLS = {
    [CELL_EMPTY]: "#141720",
    [CELL_WALL]: "#464d5e",
    [CELL_START]: "#009e73",
    [CELL_GOAL]: "#d55e00",
    [CELL_OPEN]: "#56b4e9",
    [CELL_CLOSED]: "#e69f00",
    [CELL_PATH]: "#f0e442",
    gridLine: "#262a36",
    cursorNormal: "#ffffff",
    cursorStart: "#009e73",
    cursorGoal: "#d55e00",
  };

  const shellEl = document.querySelector(".shell");
  const canvas = document.getElementById("grid-canvas");
  const ctx2d = canvas.getContext("2d");

  const algSelect = document.getElementById("alg-select");
  const heurSelect = document.getElementById("heur-select");
  const mazeSelect = document.getElementById("maze-select");
  const sizeSelect = document.getElementById("size-select");
  const brushSelect = document.getElementById("brush-select");
  const speedSelect = document.getElementById("speed-select");
  const styleSelect = document.getElementById("style-select");
  const infoAlgText = document.getElementById("info-alg-text");
  const infoMazeText = document.getElementById("info-maze-text");

  const hudTopText = document.getElementById("hud-top-text");
  const hudCursorText = document.getElementById("hud-cursor-text");
  const hudBottomText = document.getElementById("hud-bottom-text");
  const statExp = document.getElementById("stat-exp");
  const statOpen = document.getElementById("stat-open");
  const statLen = document.getElementById("stat-len");
  const statTime = document.getElementById("stat-time");

  const btnF1 = document.getElementById("btn-f1");
  const btnF2 = document.getElementById("btn-f2");
  const btnF3 = document.getElementById("btn-f3");
  const btnF4 = document.getElementById("btn-f4");
  const btnF5 = document.getElementById("btn-f5");
  const btnGenMaze = document.getElementById("btn-gen-maze");
  const btnClearSearch = document.getElementById("btn-clear-search");
  const btnClearWalls = document.getElementById("btn-clear-walls");

  let wasm = null;
  let gridW = 32;
  let gridH = 19;
  let gridStride = 32;
  let cellPx = 20;

  let currentAlg = 0;
  let currentHeur = 0;
  let currentMaze = 1;
  let currentSpeed = 3;
  let cellSymbols = true;
  let brushMode = 0;
  let cursor = { x: 16, y: 9 };

  let animFrameId = null;
  let lastStepTime = 0;
  let pointerMode = null;

  function stopAnimation() {
    if (animFrameId !== null) {
      cancelAnimationFrame(animFrameId);
      animFrameId = null;
    }
    lastStepTime = 0;
  }

  function updateHeurDisabled() {
    const usesHeur = currentAlg === ALG_ASTAR || currentAlg === ALG_GREEDY_BFS;
    heurSelect.disabled = !usesHeur;
  }

  function updateInfoPanel() {
    const usesHeur = currentAlg === ALG_ASTAR || currentAlg === ALG_GREEDY_BFS;
    const heurSuffix = usesHeur
      ? ` Heuristic (${HEUR_NAMES[currentHeur]}): ${HEUR_INFO[currentHeur]}`
      : "";
    infoAlgText.textContent = `${ALG_INFO[currentAlg]}${heurSuffix}`;
    infoMazeText.textContent = MAZE_INFO[currentMaze];
  }

  function drawCellSymbol(x, y, state) {
    const px = x * cellPx + 1;
    const py = y * cellPx + 1;
    const size = cellPx - 2;
    const cx = Math.round(px + size / 2);
    const cy = Math.round(py + size / 2);

    ctx2d.save();

    if (state === CELL_START || state === CELL_GOAL) {
      ctx2d.fillStyle = "#ffffff";
      ctx2d.font = `bold ${Math.max(9, Math.floor(size * 0.65))}px ui-monospace, SFMono-Regular, Menlo, Consolas, monospace`;
      ctx2d.textAlign = "center";
      ctx2d.textBaseline = "middle";
      ctx2d.fillText(state === CELL_START ? "S" : "G", cx, cy + 0.5);
    } else if (state === CELL_WALL) {
      ctx2d.beginPath();
      ctx2d.rect(px, py, size, size);
      ctx2d.clip();
      ctx2d.strokeStyle = "#a6b0c4";
      ctx2d.lineWidth = Math.max(1.2, size * 0.11);
      ctx2d.beginPath();
      ctx2d.moveTo(px + 1, py + size - 1);
      ctx2d.lineTo(px + size - 1, py + 1);
      ctx2d.moveTo(px + 1, py + size * 0.42);
      ctx2d.lineTo(px + size * 0.42, py + 1);
      ctx2d.moveTo(px + size * 0.58, py + size - 1);
      ctx2d.lineTo(px + size - 1, py + size * 0.58);
      ctx2d.stroke();
    } else if (state === CELL_OPEN) {
      ctx2d.strokeStyle = "#0b0d12";
      ctx2d.lineWidth = Math.max(1.4, size * 0.13);
      ctx2d.beginPath();
      ctx2d.arc(cx, cy, size * 0.28, 0, Math.PI * 2);
      ctx2d.stroke();
    } else if (state === CELL_CLOSED) {
      const r = size * 0.28;
      ctx2d.strokeStyle = "#0b0d12";
      ctx2d.lineWidth = Math.max(1.3, size * 0.12);
      ctx2d.lineCap = "round";
      ctx2d.beginPath();
      ctx2d.moveTo(cx - r, cy - r);
      ctx2d.lineTo(cx + r, cy + r);
      ctx2d.moveTo(cx + r, cy - r);
      ctx2d.lineTo(cx - r, cy + r);
      ctx2d.stroke();
    } else if (state === CELL_PATH) {
      const r = size * 0.36;
      ctx2d.fillStyle = "#0b0d12";
      ctx2d.beginPath();
      ctx2d.moveTo(cx, cy - r);
      ctx2d.lineTo(cx + r, cy);
      ctx2d.lineTo(cx, cy + r);
      ctx2d.lineTo(cx - r, cy);
      ctx2d.closePath();
      ctx2d.fill();
    }

    ctx2d.restore();
  }

  function render() {
    if (!wasm) {
      return;
    }

    const palette = cellSymbols ? PALETTE_SYMBOLS : PALETTE_DEFAULT;
    if (shellEl) {
      shellEl.classList.toggle("symbols-mode", cellSymbols);
    }

    const cellsPtr = wasm._web_get_cells_ptr();
    const cells = wasm.HEAPU8.subarray(cellsPtr, cellsPtr + gridStride * gridH);
    const sx = wasm._web_get_start_x();
    const sy = wasm._web_get_start_y();
    const gx = wasm._web_get_goal_x();
    const gy = wasm._web_get_goal_y();

    ctx2d.fillStyle = palette.gridLine;
    ctx2d.fillRect(0, 0, canvas.width, canvas.height);

    for (let y = 0; y < gridH; y++) {
      for (let x = 0; x < gridW; x++) {
        let state = cells[y * gridStride + x];
        if (x === sx && y === sy) {
          state = CELL_START;
        } else if (x === gx && y === gy) {
          state = CELL_GOAL;
        }
        ctx2d.fillStyle = palette[state] || palette[CELL_EMPTY];
        ctx2d.fillRect(x * cellPx + 1, y * cellPx + 1, cellPx - 2, cellPx - 2);
        if (cellSymbols) {
          drawCellSymbol(x, y, state);
        }
      }
    }

    let cursorColor = palette.cursorNormal;
    if (brushMode === 1) {
      cursorColor = palette.cursorStart;
    } else if (brushMode === 2) {
      cursorColor = palette.cursorGoal;
    }
    ctx2d.strokeStyle = cursorColor;
    ctx2d.lineWidth = 2;
    ctx2d.strokeRect(cursor.x * cellPx + 1, cursor.y * cellPx + 1, cellPx - 2, cellPx - 2);

    const usesHeur = currentAlg === ALG_ASTAR || currentAlg === ALG_GREEDY_BFS;
    const heurLabel = usesHeur ? HEUR_NAMES[currentHeur] : "-";
    const speedLabel = SPEED_NAMES[currentSpeed];
    hudTopText.textContent =
      `${ALG_NAMES[currentAlg]} [${heurLabel}] | ${MAZE_NAMES[currentMaze]} | ${speedLabel}`;
    hudCursorText.textContent = `(${cursor.x}, ${cursor.y})`;

    const status = wasm._web_get_status();
    const exp = wasm._web_get_nodes_expanded();
    const peak = wasm._web_get_peak_open_set();
    const len = wasm._web_get_path_length();
    const timeUs = wasm._web_get_execution_time_us();
    const found = wasm._web_get_path_found() === 1;

    statExp.textContent = `Exp: ${exp}`;
    statOpen.textContent = `Peak: ${peak}`;
    statLen.textContent = `Len: ${len}`;
    statTime.textContent = `Time: ${timeUs} us`;

    let nextF5 = "RUN";
    if (status === SEARCH_IN_PROGRESS) {
      hudBottomText.textContent = "Searching...";
      nextF5 = "CANCEL";
    } else if (status === SEARCH_FOUND) {
      hudBottomText.textContent = found ? "Path Found" : "No Path";
      nextF5 = "RESET";
    } else if (status === SEARCH_EXHAUSTED) {
      hudBottomText.textContent = "No Path";
      nextF5 = "RESET";
    } else {
      hudBottomText.textContent = "Ready";
    }
    if (btnF5.dataset.action !== nextF5) {
      btnF5.dataset.action = nextF5;
      btnF5.innerHTML = `<span>F5</span>${nextF5}`;
    }

    algSelect.value = String(currentAlg);
    heurSelect.value = String(currentHeur);
    mazeSelect.value = String(currentMaze);
    brushSelect.value = String(brushMode);
    speedSelect.value = String(currentSpeed);
    styleSelect.value = cellSymbols ? "1" : "0";
    updateHeurDisabled();
    updateInfoPanel();
  }

  function stepLoop(timestamp) {
    if (!wasm) {
      return;
    }
    if (currentSpeed === SPEED_INSTANT) {
      wasm._web_search_solve();
      animFrameId = null;
      lastStepTime = 0;
      render();
      return;
    }

    const delay = SPEED_DELAY_MS[currentSpeed];
    const stepsPerTick = SPEED_STEPS_PER_TICK[currentSpeed] || 1;
    if (lastStepTime === 0 || timestamp - lastStepTime >= delay) {
      lastStepTime = timestamp;
      let st = SEARCH_IN_PROGRESS;
      for (let i = 0; i < stepsPerTick && st === SEARCH_IN_PROGRESS; i++) {
        st = wasm._web_search_step();
      }
      render();
      if (st !== SEARCH_IN_PROGRESS) {
        animFrameId = null;
        lastStepTime = 0;
        return;
      }
    }
    animFrameId = requestAnimationFrame(stepLoop);
  }

  function triggerSearchAction() {
    if (!wasm) {
      return;
    }
    const status = wasm._web_get_status();
    if (status !== SEARCH_IDLE) {
      stopAnimation();
      wasm._web_clear_search();
      render();
      return;
    }

    wasm._web_search_init(currentAlg, currentHeur);
    if (currentSpeed === SPEED_INSTANT) {
      wasm._web_search_solve();
      render();
    } else {
      lastStepTime = 0;
      render();
      animFrameId = requestAnimationFrame(stepLoop);
    }
  }

  function applySpeedChange(newSpeed) {
    currentSpeed = newSpeed;
    if (wasm && wasm._web_get_status() === SEARCH_IN_PROGRESS && currentSpeed === SPEED_INSTANT) {
      stopAnimation();
      wasm._web_search_solve();
    }
    render();
  }

  function generateCurrentMaze() {
    if (!wasm) {
      return;
    }
    stopAnimation();
    wasm._web_generate_maze(currentMaze);
    render();
  }

  function cellFromPointerEvent(ev) {
    const rect = canvas.getBoundingClientRect();
    const scaleX = canvas.width / rect.width;
    const scaleY = canvas.height / rect.height;
    const px = (ev.clientX - rect.left) * scaleX;
    const py = (ev.clientY - rect.top) * scaleY;
    const x = Math.max(0, Math.min(gridW - 1, Math.floor(px / cellPx)));
    const y = Math.max(0, Math.min(gridH - 1, Math.floor(py / cellPx)));
    return { x, y };
  }

  function applyPointerCell(x, y) {
    cursor = { x, y };
    if (pointerMode === "start") {
      wasm._web_set_start(x, y);
    } else if (pointerMode === "goal") {
      wasm._web_set_goal(x, y);
    } else if (pointerMode === "draw") {
      wasm._web_set_wall(x, y, 1);
    } else if (pointerMode === "erase") {
      wasm._web_set_wall(x, y, 0);
    }
    render();
  }

  canvas.addEventListener("pointerdown", (ev) => {
    if (!wasm) {
      return;
    }
    stopAnimation();
    canvas.setPointerCapture(ev.pointerId);
    const { x, y } = cellFromPointerEvent(ev);
    const sx = wasm._web_get_start_x();
    const sy = wasm._web_get_start_y();
    const gx = wasm._web_get_goal_x();
    const gy = wasm._web_get_goal_y();

    if (brushMode === 1 || (x === sx && y === sy)) {
      pointerMode = "start";
    } else if (brushMode === 2 || (x === gx && y === gy)) {
      pointerMode = "goal";
    } else {
      const cellsPtr = wasm._web_get_cells_ptr();
      const currentCell = wasm.HEAPU8[cellsPtr + y * gridStride + x];
      pointerMode = currentCell === CELL_WALL ? "erase" : "draw";
    }
    applyPointerCell(x, y);
  });

  canvas.addEventListener("pointermove", (ev) => {
    if (!wasm || !pointerMode) {
      return;
    }
    const { x, y } = cellFromPointerEvent(ev);
    if (x !== cursor.x || y !== cursor.y) {
      applyPointerCell(x, y);
    }
  });

  function endPointer() {
    pointerMode = null;
  }

  canvas.addEventListener("pointerup", endPointer);
  canvas.addEventListener("pointercancel", endPointer);

  algSelect.addEventListener("change", () => {
    currentAlg = Number(algSelect.value);
    algSelect.blur();
    render();
  });

  heurSelect.addEventListener("change", () => {
    currentHeur = Number(heurSelect.value);
    heurSelect.blur();
    render();
  });

  function applyCanvasDimensions() {
    gridW = wasm._web_grid_width();
    gridH = wasm._web_grid_height();
    gridStride = wasm._web_get_grid_stride();
    cellPx = Math.max(8, Math.floor(640 / gridW));
    canvas.width = gridW * cellPx;
    canvas.height = gridH * cellPx;
    cursor.x = Math.min(cursor.x, gridW - 1);
    cursor.y = Math.min(cursor.y, gridH - 1);
  }

  mazeSelect.addEventListener("change", () => {
    currentMaze = Number(mazeSelect.value);
    mazeSelect.blur();
    generateCurrentMaze();
  });

  if (sizeSelect) {
    sizeSelect.addEventListener("change", () => {
      if (!wasm) {
        return;
      }
      stopAnimation();
      const [wStr, hStr] = sizeSelect.value.split("x");
      wasm._web_set_grid_size(Number(wStr), Number(hStr));
      applyCanvasDimensions();
      wasm._web_generate_maze(currentMaze);
      sizeSelect.blur();
      render();
    });
  }

  brushSelect.addEventListener("change", () => {
    brushMode = Number(brushSelect.value);
    brushSelect.blur();
    render();
  });

  speedSelect.addEventListener("change", () => {
    speedSelect.blur();
    applySpeedChange(Number(speedSelect.value));
  });

  styleSelect.addEventListener("change", () => {
    cellSymbols = styleSelect.value === "1";
    styleSelect.blur();
    render();
  });

  btnF1.addEventListener("click", () => {
    currentAlg = (currentAlg + 1) % ALG_NAMES.length;
    render();
  });

  btnF2.addEventListener("click", () => {
    currentHeur = (currentHeur + 1) % HEUR_NAMES.length;
    render();
  });

  btnF3.addEventListener("click", () => {
    currentMaze = (currentMaze + 1) % MAZE_NAMES.length;
    generateCurrentMaze();
  });

  btnF4.addEventListener("click", () => {
    applySpeedChange((currentSpeed + 1) % SPEED_NAMES.length);
  });

  btnF5.addEventListener("click", triggerSearchAction);

  btnGenMaze.addEventListener("click", () => {
    generateCurrentMaze();
  });

  btnClearSearch.addEventListener("click", () => {
    if (!wasm) {
      return;
    }
    stopAnimation();
    wasm._web_clear_search();
    render();
  });

  btnClearWalls.addEventListener("click", () => {
    if (!wasm) {
      return;
    }
    stopAnimation();
    wasm._web_clear_walls();
    render();
  });

  window.addEventListener("keydown", (ev) => {
    if (!wasm) {
      return;
    }
    if (ev.target && ev.target.tagName === "SELECT") {
      return;
    }

    let handled = true;
    switch (ev.key) {
      case "ArrowUp":
      case "w":
      case "W":
        if (cursor.y > 0) cursor.y--;
        break;
      case "ArrowDown":
      case "s":
      case "S":
        if (cursor.y < gridH - 1) cursor.y++;
        break;
      case "ArrowLeft":
      case "a":
      case "A":
        if (cursor.x > 0) cursor.x--;
        break;
      case "ArrowRight":
      case "d":
      case "D":
        if (cursor.x < gridW - 1) cursor.x++;
        break;
      case " ":
      case "Enter":
        stopAnimation();
        if (brushMode === 1) {
          wasm._web_set_start(cursor.x, cursor.y);
        } else if (brushMode === 2) {
          wasm._web_set_goal(cursor.x, cursor.y);
        } else {
          wasm._web_toggle_wall(cursor.x, cursor.y);
        }
        break;
      case "1":
        currentAlg = (currentAlg + 1) % ALG_NAMES.length;
        break;
      case "2":
        currentHeur = (currentHeur + 1) % HEUR_NAMES.length;
        break;
      case "3":
        currentMaze = (currentMaze + 1) % MAZE_NAMES.length;
        generateCurrentMaze();
        return;
      case "4":
        applySpeedChange((currentSpeed + 1) % SPEED_NAMES.length);
        return;
      case "5":
        triggerSearchAction();
        return;
      case "c":
      case "C":
        stopAnimation();
        if (wasm._web_get_status() !== SEARCH_IDLE) {
          wasm._web_clear_search();
        } else {
          wasm._web_clear_walls();
        }
        break;
      default:
        handled = false;
    }

    if (handled) {
      ev.preventDefault();
      if (brushMode === 1 && ["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "w", "W", "a", "A", "s", "S", "d", "D"].includes(ev.key)) {
        wasm._web_set_start(cursor.x, cursor.y);
      } else if (brushMode === 2 && ["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "w", "W", "a", "A", "s", "S", "d", "D"].includes(ev.key)) {
        wasm._web_set_goal(cursor.x, cursor.y);
      }
      render();
    }
  });

  if (typeof createPathfindModule === "function") {
    createPathfindModule().then((mod) => {
      wasm = mod;
      wasm._web_init();
      applyCanvasDimensions();
      wasm._web_generate_maze(currentMaze);
      render();
    }).catch((err) => {
      hudTopText.textContent = "Failed to load WebAssembly module";
      hudBottomText.textContent = String(err);
    });
  } else {
    hudTopText.textContent = "pathfind.js not built";
    hudBottomText.textContent = "Run emcc build to generate WASM";
  }
})();
