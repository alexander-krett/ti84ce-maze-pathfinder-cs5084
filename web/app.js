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

  const ALG_NAMES = ["A*", "Dijkstra", "Greedy BFS", "BFS"];
  const HEUR_NAMES = ["Manhattan", "Euclidean", "Chebyshev", "Octile"];
  const MAZE_NAMES = ["Prim's", "Kruskal's", "Rec Division", "Open Grid"];

  const PALETTE = {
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

  const canvas = document.getElementById("grid-canvas");
  const ctx2d = canvas.getContext("2d");

  const algSelect = document.getElementById("alg-select");
  const heurSelect = document.getElementById("heur-select");
  const mazeSelect = document.getElementById("maze-select");
  const brushSelect = document.getElementById("brush-select");
  const modeToggle = document.getElementById("mode-toggle");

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
  let gridH = 20;
  let cellPx = 20;

  let currentAlg = 0;
  let currentHeur = 0;
  let currentMaze = 1;
  let animatedMode = true;
  let brushMode = 0;
  let cursor = { x: 16, y: 10 };

  let animFrameId = null;
  let pointerMode = null;

  function stopAnimation() {
    if (animFrameId !== null) {
      cancelAnimationFrame(animFrameId);
      animFrameId = null;
    }
  }

  function updateHeurDisabled() {
    const usesHeur = currentAlg === ALG_ASTAR || currentAlg === ALG_GREEDY_BFS;
    heurSelect.disabled = !usesHeur;
  }

  function render() {
    if (!wasm) {
      return;
    }

    const cellsPtr = wasm._web_get_cells_ptr();
    const cells = wasm.HEAPU8.subarray(cellsPtr, cellsPtr + gridW * gridH);
    const sx = wasm._web_get_start_x();
    const sy = wasm._web_get_start_y();
    const gx = wasm._web_get_goal_x();
    const gy = wasm._web_get_goal_y();

    ctx2d.fillStyle = PALETTE.gridLine;
    ctx2d.fillRect(0, 0, canvas.width, canvas.height);

    for (let y = 0; y < gridH; y++) {
      for (let x = 0; x < gridW; x++) {
        let state = cells[y * gridW + x];
        if (x === sx && y === sy) {
          state = CELL_START;
        } else if (x === gx && y === gy) {
          state = CELL_GOAL;
        }
        ctx2d.fillStyle = PALETTE[state] || PALETTE[CELL_EMPTY];
        ctx2d.fillRect(x * cellPx + 1, y * cellPx + 1, cellPx - 2, cellPx - 2);
      }
    }

    let cursorColor = PALETTE.cursorNormal;
    if (brushMode === 1) {
      cursorColor = PALETTE.cursorStart;
    } else if (brushMode === 2) {
      cursorColor = PALETTE.cursorGoal;
    }
    ctx2d.strokeStyle = cursorColor;
    ctx2d.lineWidth = 2;
    ctx2d.strokeRect(cursor.x * cellPx + 1, cursor.y * cellPx + 1, cellPx - 2, cellPx - 2);

    const usesHeur = currentAlg === ALG_ASTAR || currentAlg === ALG_GREEDY_BFS;
    const heurLabel = usesHeur ? HEUR_NAMES[currentHeur] : "-";
    const modeLabel = animatedMode ? "Anim" : "Inst";
    hudTopText.textContent =
      `${ALG_NAMES[currentAlg]} [${heurLabel}] | ${MAZE_NAMES[currentMaze]} | ${modeLabel}`;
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

    if (status === SEARCH_IN_PROGRESS) {
      hudBottomText.textContent = "Searching...";
      btnF5.innerHTML = "<span>F5</span>CANCEL";
    } else if (status === SEARCH_FOUND) {
      hudBottomText.textContent = found ? "Path Found" : "No Path";
      btnF5.innerHTML = "<span>F5</span>RESET";
    } else if (status === SEARCH_EXHAUSTED) {
      hudBottomText.textContent = "No Path";
      btnF5.innerHTML = "<span>F5</span>RESET";
    } else {
      hudBottomText.textContent = "Ready";
      btnF5.innerHTML = "<span>F5</span>RUN";
    }

    algSelect.value = String(currentAlg);
    heurSelect.value = String(currentHeur);
    mazeSelect.value = String(currentMaze);
    brushSelect.value = String(brushMode);
    modeToggle.textContent = animatedMode ? "Animated" : "Instant";
    updateHeurDisabled();
  }

  function stepLoop() {
    if (!wasm) {
      return;
    }
    let st = SEARCH_IN_PROGRESS;
    for (let i = 0; i < 2; i++) {
      st = wasm._web_search_step();
      if (st !== SEARCH_IN_PROGRESS) {
        break;
      }
    }
    render();
    if (st === SEARCH_IN_PROGRESS) {
      animFrameId = requestAnimationFrame(stepLoop);
    } else {
      animFrameId = null;
    }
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
    if (animatedMode) {
      render();
      animFrameId = requestAnimationFrame(stepLoop);
    } else {
      wasm._web_search_solve();
      render();
    }
  }

  function generateCurrentMaze(advance) {
    if (!wasm) {
      return;
    }
    stopAnimation();
    wasm._web_generate_maze(currentMaze);
    if (advance) {
      currentMaze = (currentMaze + 1) % MAZE_NAMES.length;
    }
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
      const currentCell = wasm.HEAPU8[cellsPtr + y * gridW + x];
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
    render();
  });

  heurSelect.addEventListener("change", () => {
    currentHeur = Number(heurSelect.value);
    render();
  });

  mazeSelect.addEventListener("change", () => {
    currentMaze = Number(mazeSelect.value);
    generateCurrentMaze(false);
  });

  brushSelect.addEventListener("change", () => {
    brushMode = Number(brushSelect.value);
    render();
  });

  modeToggle.addEventListener("click", () => {
    animatedMode = !animatedMode;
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
    generateCurrentMaze(true);
  });

  btnF4.addEventListener("click", () => {
    animatedMode = !animatedMode;
    render();
  });

  btnF5.addEventListener("click", triggerSearchAction);

  btnGenMaze.addEventListener("click", () => {
    generateCurrentMaze(false);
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
        generateCurrentMaze(true);
        return;
      case "4":
        animatedMode = !animatedMode;
        break;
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
      gridW = wasm._web_grid_width();
      gridH = wasm._web_grid_height();
      cellPx = Math.floor(canvas.width / gridW);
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
