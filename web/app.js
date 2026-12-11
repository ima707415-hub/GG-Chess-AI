import { Chess } from "https://cdn.jsdelivr.net/npm/chess.js@1.4.0/+esm";
import createGGChessModule from "./ggchess.js";

const boardElement = document.querySelector("#board");
const statusElement = document.querySelector("#status");
const moveListElement = document.querySelector("#move-list");
const sideSelect = document.querySelector("#side");
const depthSelect = document.querySelector("#depth");
const newGameButton = document.querySelector("#new-game");
const undoButton = document.querySelector("#undo");

const glyphs = {
  w: { k: "♔", q: "♕", r: "♖", b: "♗", n: "♘", p: "♙" },
  b: { k: "♚", q: "♛", r: "♜", b: "♝", n: "♞", p: "♟" }
};
let engine = null;
let game = new Chess();
let humanColor = "w";
let selectedSquare = null;
let thinking = false;

function filesForBoard() {
  return humanColor === "w" ? "abcdefgh".split("") : "hgfedcba".split("");
}
function ranksForBoard() {
  return humanColor === "w" ? [8,7,6,5,4,3,2,1] : [1,2,3,4,5,6,7,8];
}
function legalTargets(square) {
  return game.moves({ square, verbose: true }).map(move => move.to);
}
function render() {
  boardElement.replaceChildren();
  const targets = selectedSquare ? legalTargets(selectedSquare) : [];
  for (const rank of ranksForBoard()) {
    for (const file of filesForBoard()) {
      const square = file + rank;
      const piece = game.get(square);
      const button = document.createElement("button");
      button.type = "button";
      button.className = "square " + ((file.charCodeAt(0) + rank) % 2 ? "dark" : "light");
      if (square === selectedSquare) button.classList.add("selected");
      if (targets.includes(square)) button.classList.add(piece ? "capture" : "target");
      button.setAttribute("aria-label", square + (piece ? " " + piece.color + piece.type : ""));
      if (piece) button.textContent = glyphs[piece.color][piece.type];
      button.addEventListener("click", () => onSquareClick(square));
      boardElement.append(button);
    }
  }
  const history = game.history();
  moveListElement.textContent = history.length ? history.map((move, i) => (i % 2 === 0 ? (Math.floor(i / 2) + 1) + ". " : "") + move).join(" ") : "Пока нет ходов";
  undoButton.disabled = thinking || history.length === 0;
  updateStatus();
}
function updateStatus() {
  if (game.isCheckmate()) {
    statusElement.textContent = game.turn() === humanColor ? "Мат. GG Chess AI победил." : "Мат! Ты победил.";
  } else if (game.isDraw()) {
    statusElement.textContent = "Ничья.";
  } else if (game.isCheck()) {
    statusElement.textContent = "Шах! " + (game.turn() === humanColor ? "Твой ход." : "Ход GG Chess AI.");
  } else if (thinking) {
    statusElement.textContent = "GG Chess AI думает…";
  } else {
    statusElement.textContent = game.turn() === humanColor ? "Твой ход." : "Ход GG Chess AI.";
  }
}
function onSquareClick(square) {
  if (thinking || !engine || game.isGameOver() || game.turn() !== humanColor) return;
  const piece = game.get(square);
  if (selectedSquare) {
    const options = game.moves({ square: selectedSquare, verbose: true });
    const target = options.find(move => move.to === square);
    if (target) {
      try {
        game.move({ from: selectedSquare, to: square, promotion: "q" });
        selectedSquare = null;
        render();
        window.setTimeout(engineTurn, 40);
        return;
      } catch (_) {}
    }
  }
  selectedSquare = piece && piece.color === humanColor ? square : null;
  render();
}
async function engineTurn() {
  if (!engine || game.isGameOver() || game.turn() === humanColor) return;
  thinking = true;
  render();
  await new Promise(resolve => window.setTimeout(resolve, 25));
  try {
    const uci = engine.bestMove(game.fen(), Number(depthSelect.value));
    if (!uci || uci.length < 4) {
      statusElement.textContent = "GG Chess AI не вернул ход. Партия завершена.";
    } else {
      const move = { from: uci.slice(0,2), to: uci.slice(2,4) };
      if (uci.length > 4) move.promotion = uci[4];
      game.move(move);
    }
  } catch (error) {
    console.error(error);
    statusElement.textContent = "Ошибка движка. Обнови страницу и попробуй снова.";
  }
  thinking = false;
  render();
}
function startGame() {
  game = new Chess();
  humanColor = sideSelect.value;
  selectedSquare = null;
  render();
  if (humanColor === "b") window.setTimeout(engineTurn, 50);
}
newGameButton.addEventListener("click", startGame);
undoButton.addEventListener("click", () => {
  if (thinking) return;
  if (game.history().length) game.undo();
  if (game.turn() !== humanColor && game.history().length) game.undo();
  selectedSquare = null;
  render();
});

render();
try {
  engine = await createGGChessModule();
  newGameButton.disabled = false;
  statusElement.textContent = "Движок загружен. Начинай партию!";
  startGame();
} catch (error) {
  console.error(error);
  statusElement.textContent = "Не удалось загрузить GG Chess AI. Проверь подключение и обнови страницу.";
}
