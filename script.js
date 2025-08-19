(() => {
	const WHITE = 'w';
	const BLACK = 'b';
	const EMPTY = '.';
	const TYPES = { P:'P', R:'R', N:'N', B:'B', Q:'Q', K:'K' };
	const UNICODE = {
		w: { K:'\u2654', Q:'\u2655', R:'\u2656', B:'\u2657', N:'\u2658', P:'\u2659' },
		b: { K:'\u265A', Q:'\u265B', R:'\u265C', B:'\u265D', N:'\u265E', P:'\u265F' }
	};

	let board = createInitialBoard();
	let current = WHITE;
	let selected = null;
	let legalTargets = [];
	let whiteInCheck = false;
	let blackInCheck = false;
	let enPassant = null; // {r,c} target square
	let moveHistory = [];
	let whiteCanCastleK = true, whiteCanCastleQ = true;
	let blackCanCastleK = true, blackCanCastleQ = true;
	let flipped = false;

	const boardEl = document.getElementById('board');
	const statusEl = document.getElementById('status');
	const movesList = document.getElementById('movesList');
	// Checkmate overlay element
	const checkmateOverlay = document.getElementById('checkmateOverlay');
	document.getElementById('newGameBtn').addEventListener('click', () => newGame());
	document.getElementById('flipBtn').addEventListener('click', () => { 
		flipped = !flipped; 
		hideCheckmate();
		render(); 
	});

	// Promotion modal elements
	const promotionModal = document.getElementById('promotionModal');
	const promotionOptions = document.getElementById('promotionOptions');
	document.getElementById('cancelPromotion').addEventListener('click', () => hidePromotion());

	// Checkmate overlay functions
	function showCheckmate(winnerColor) {
		const winnerText = winnerColor === WHITE ? 'White wins!' : 'Black wins!';
		document.getElementById('checkmateWinner').textContent = winnerText;
		checkmateOverlay.classList.remove('hidden');
	}

	function hideCheckmate() {
		checkmateOverlay.classList.add('hidden');
	}

	setupLabels();
	render();
	updateStatus();

	function newGame() {
		board = createInitialBoard();
		current = WHITE;
		selected = null;
		legalTargets = [];
		whiteInCheck = false; blackInCheck = false;
		enPassant = null; moveHistory = [];
		whiteCanCastleK = whiteCanCastleQ = true;
		blackCanCastleK = blackCanCastleQ = true;
		hideCheckmate();
		render();
		movesList.innerHTML = '';
		updateStatus();
	}

	function createInitialBoard() {
		const make = (t, c) => ({ t, c, moved:false });
		const empty = () => ({ t: EMPTY, c: null, moved:false });
		const b = Array.from({length:8}, () => Array.from({length:8}, empty));
		// Black back rank
		b[0] = [make(TYPES.R,BLACK), make(TYPES.N,BLACK), make(TYPES.B,BLACK), make(TYPES.Q,BLACK), make(TYPES.K,BLACK), make(TYPES.B,BLACK), make(TYPES.N,BLACK), make(TYPES.R,BLACK)];
		b[1] = Array.from({length:8}, () => make(TYPES.P,BLACK));
		// White back rank
		b[6] = Array.from({length:8}, () => make(TYPES.P,WHITE));
		b[7] = [make(TYPES.R,WHITE), make(TYPES.N,WHITE), make(TYPES.B,WHITE), make(TYPES.Q,WHITE), make(TYPES.K,WHITE), make(TYPES.B,WHITE), make(TYPES.N,WHITE), make(TYPES.R,WHITE)];
		return b;
	}

	function setupLabels() {
		const left = document.getElementById('leftLabels');
		const bottom = document.getElementById('bottomLabels');
		left.innerHTML = '';
		bottom.innerHTML = '';
		for (let r = 0; r < 8; r++) {
			const div = document.createElement('div');
			div.textContent = String(8-r);
			left.appendChild(div);
		}
		for (let c = 0; c < 8; c++) {
			const div = document.createElement('div');
			div.textContent = String.fromCharCode('a'.charCodeAt(0) + c);
			bottom.appendChild(div);
		}
	}

	function render() {
		boardEl.innerHTML = '';
		for (let r = 0; r < 8; r++) {
			for (let c = 0; c < 8; c++) {
				const [vr, vc] = visualToModel(r, c);
				const sq = document.createElement('button');
				sq.className = 'square ' + (((r+c)%2===0) ? 'light' : 'dark');
				sq.dataset.r = String(vr);
				sq.dataset.c = String(vc);
				sq.setAttribute('aria-label', coordToAlgebraic(vr, vc));
				const p = board[vr][vc];
				if (p.t !== EMPTY) {
					sq.textContent = UNICODE[p.c][p.t];
				}
				// highlights
				if (selected && selected.r === vr && selected.c === vc) sq.classList.add('highlight-selected');
				if (legalTargets.some(m => m.r === vr && m.c === vc && !m.capture)) sq.classList.add('highlight-move');
				if (legalTargets.some(m => m.r === vr && m.c === vc && m.capture)) sq.classList.add('highlight-capture');
				sq.addEventListener('click', onSquareClick);
				boardEl.appendChild(sq);
			}
		}
	}

	function onSquareClick(e) {
		const r = parseInt(e.currentTarget.dataset.r, 10);
		const c = parseInt(e.currentTarget.dataset.c, 10);
		const piece = board[r][c];
		if (!selected) {
			if (piece.t !== EMPTY && piece.c === current) {
				selected = { r, c };
				legalTargets = generateLegalMoves(r, c);
			} else {
				selected = null; legalTargets = [];
			}
			render();
			return;
		}
		// if clicking selected square, deselect
		if (selected.r === r && selected.c === c) {
			selected = null; legalTargets = [];
			render();
			return;
		}
		// attempt move
		const move = legalTargets.find(m => m.r === r && m.c === c);
		if (!move) {
			// choose new piece if same color
			if (piece.t !== EMPTY && piece.c === current) {
				selected = { r, c };
				legalTargets = generateLegalMoves(r, c);
				render();
			} else {
				selected = null; legalTargets = [];
				render();
			}
			return;
		}
		// handle promotion if pawn reaches last rank
		const from = { ...selected };
		const fromPiece = board[from.r][from.c];
		const to = { r, c };
		const isPromotion = fromPiece.t === TYPES.P && (to.r === 0 || to.r === 7);
		if (isPromotion && !move.promo) {
			// open modal to choose piece, then apply
			openPromotion(from, to, (promoType) => {
				applyMove(from, to, { promo: promoType });
			});
			return;
		}
		applyMove(from, to, { promo: move.promo || null });
	}

	function coordToAlgebraic(r, c) {
		return String.fromCharCode('a'.charCodeAt(0)+c) + (8-r);
	}

	function visualToModel(r, c) {
		if (!flipped) return [r, c];
		return [7-r, 7-c];
	}

	function other(color) { return color === WHITE ? BLACK : WHITE; }

	function cloneState() {
		return {
			board: board.map(row => row.map(p => ({ t:p.t, c:p.c, moved:p.moved }))),
			current,
			enPassant: enPassant ? { ...enPassant } : null,
			whiteCanCastleK,
			whiteCanCastleQ,
			blackCanCastleK,
			blackCanCastleQ,
			whiteInCheck,
			blackInCheck
		};
	}
	function restoreState(s) {
		board = s.board.map(row => row.map(p => ({ t:p.t, c:p.c, moved:p.moved })));
		current = s.current;
		enPassant = s.enPassant ? { ...s.enPassant } : null;
		whiteCanCastleK = s.whiteCanCastleK;
		whiteCanCastleQ = s.whiteCanCastleQ;
		blackCanCastleK = s.blackCanCastleK;
		blackCanCastleQ = s.blackCanCastleQ;
		whiteInCheck = s.whiteInCheck;
		blackInCheck = s.blackInCheck;
	}

	function generateLegalMoves(r, c) {
		const piece = board[r][c];
		if (piece.t === EMPTY || piece.c !== current) return [];
		const pseudo = generatePseudoMoves(r, c, piece);
		// filter out moves that leave king in check
		const legal = [];
		for (const m of pseudo) {
			const snapshot = cloneState();
			makeMoveInternal({ from:{r,c}, to:{r:m.r, c:m.c}, promo:m.promo||null, enPassant:m.enPassant||false, castle:m.castle||null });
			const inCheck = isKingInCheck(current === WHITE ? WHITE : BLACK); // after makeMoveInternal we toggled current; simpler: check opponent? we'll restore state then evaluate correctly
			restoreState(snapshot);
			// after move, side to move becomes other(current). We want to ensure our own king not in check post-move.
			// Re-simulate and evaluate properly
			makeMoveInternal({ from:{r,c}, to:{r:m.r, c:m.c}, promo:m.promo||null, enPassant:m.enPassant||false, castle:m.castle||null }, /*toggle*/false);
			const ourColor = piece.c;
			const bad = isKingInCheck(ourColor);
			restoreState(snapshot);
			if (!bad) legal.push(m);
		}
		return legal;
	}

	function generatePseudoMoves(r, c, piece) {
		const moves = [];
		switch (piece.t) {
			case TYPES.P: genPawnMoves(r, c, piece, moves); break;
			case TYPES.N: genKnightMoves(r, c, piece, moves); break;
			case TYPES.B: genSliding(r, c, piece, moves, [[1,1],[1,-1],[-1,1],[-1,-1]]); break;
			case TYPES.R: genSliding(r, c, piece, moves, [[1,0],[-1,0],[0,1],[0,-1]]); break;
			case TYPES.Q: genSliding(r, c, piece, moves, [[1,1],[1,-1],[-1,1],[-1,-1],[1,0],[-1,0],[0,1],[0,-1]]); break;
			case TYPES.K: genKingMoves(r, c, piece, moves); break;
		}
		return moves;
	}

	function pushIfValid(moves, r, c, piece, captureOnly=false) {
		if (r<0||r>7||c<0||c>7) return false;
		const target = board[r][c];
		if (target.t === EMPTY) { if (!captureOnly) moves.push({ r, c, capture:false }); return true; }
		if (target.c !== piece.c) { moves.push({ r, c, capture:true }); }
		return false; // blocked
	}
	function genSliding(r, c, piece, moves, dirs) {
		for (const [dr,dc] of dirs) {
			let nr=r+dr, nc=c+dc;
			while (nr>=0&&nr<8&&nc>=0&&nc<8) {
				const target = board[nr][nc];
				if (target.t === EMPTY) { moves.push({ r:nr, c:nc, capture:false }); }
				else { if (target.c !== piece.c) moves.push({ r:nr, c:nc, capture:true }); break; }
				nr+=dr; nc+=dc;
			}
		}
	}
	function genKnightMoves(r, c, piece, moves) {
		const deltas = [[2,1],[2,-1],[-2,1],[-2,-1],[1,2],[1,-2],[-1,2],[-1,-2]];
		for (const [dr,dc] of deltas) pushIfValid(moves, r+dr, c+dc, piece);
	}
	function genPawnMoves(r, c, piece, moves) {
		const dir = piece.c === WHITE ? -1 : 1;
		// forward
		if (inside(r+dir,c) && board[r+dir][c].t === EMPTY) {
			moves.push({ r:r+dir, c, capture:false });
			if (!piece.moved && inside(r+2*dir,c) && board[r+2*dir][c].t === EMPTY) {
				moves.push({ r:r+2*dir, c, capture:false });
			}
		}
		// captures
		for (const dc of [-1,1]) {
			const tr = r+dir, tc = c+dc;
			if (!inside(tr,tc)) continue;
			if (board[tr][tc].t !== EMPTY && board[tr][tc].c !== piece.c) moves.push({ r:tr, c:tc, capture:true });
			// en passant
			if (enPassant && enPassant.r === tr && enPassant.c === tc) moves.push({ r:tr, c:tc, capture:true, enPassant:true });
		}
	}
	function genKingMoves(r, c, piece, moves) {
		for (let dr=-1; dr<=1; dr++) for (let dc=-1; dc<=1; dc++) if (dr||dc) pushIfValid(moves, r+dr, c+dc, piece);
		// castling
		if (!piece.moved && !isSquareAttacked(r,c, other(piece.c))) {
			// king side
			if (canCastle(piece.c, true)) moves.push({ r, c:c+2, capture:false, castle:'K' });
			// queen side
			if (canCastle(piece.c, false)) moves.push({ r, c:c-2, capture:false, castle:'Q' });
		}
	}

	function canCastle(color, kingSide) {
		const back = color===WHITE ? 7 : 0;
		const rookCol = kingSide ? 7 : 0;
		const path = kingSide ? [5,6] : [1,2,3];
		const rook = board[back][rookCol];
		const king = board[back][4];
		if (king.t!==TYPES.K || rook.t!==TYPES.R || king.c!==color || rook.c!==color) return false;
		if (king.moved || rook.moved) return false;
		// check path empty
		for (const col of path) if (board[back][col].t !== EMPTY) return false;
		// squares must not be attacked: current, and squares king passes over and lands on
		const colsToCheck = kingSide ? [4,5,6] : [4,3,2];
		for (const col of colsToCheck) if (isSquareAttacked(back, col, other(color))) return false;
		return true;
	}

	function makeMoveInternal(m, toggleTurn=true) {
		const { from, to, promo, enPassant:ep, castle } = m;
		const piece = board[from.r][from.c];
		// update enPassant default
		enPassant = null;
		if (castle) {
			// move king
			board[to.r][to.c] = { ...piece, moved:true };
			board[from.r][from.c] = { t:EMPTY, c:null, moved:false };
			// move rook
			const back = to.r;
			if (castle==='K') {
				board[back][5] = { ...board[back][7], moved:true };
				board[back][7] = { t:EMPTY, c:null, moved:false };
			} else {
				board[back][3] = { ...board[back][0], moved:true };
				board[back][0] = { t:EMPTY, c:null, moved:false };
			}
		} else if (ep) {
			const dir = piece.c===WHITE ? -1 : 1;
			board[to.r][to.c] = { ...piece, moved:true };
			board[from.r][from.c] = { t:EMPTY, c:null, moved:false };
			// remove captured pawn
			board[to.r - dir][to.c] = { t:EMPTY, c:null, moved:false };
		} else {
			// normal move or capture
			board[to.r][to.c] = { ...piece, moved:true };
			board[from.r][from.c] = { t:EMPTY, c:null, moved:false };
			// set enPassant if a pawn advanced two
			if (piece.t===TYPES.P && Math.abs(to.r - from.r)===2) {
				enPassant = { r:(from.r+to.r)/2, c:from.c };
			}
			// promotion
			if (promo) {
				board[to.r][to.c].t = promo;
			}
		}
		// Update castling rights conservatively based on moves
		if (piece.t===TYPES.K) {
			if (piece.c===WHITE) { whiteCanCastleK=false; whiteCanCastleQ=false; }
			else { blackCanCastleK=false; blackCanCastleQ=false; }
		}
		if (piece.t===TYPES.R) {
			if (piece.c===WHITE) {
				if (from.r===7 && from.c===7) whiteCanCastleK=false;
				if (from.r===7 && from.c===0) whiteCanCastleQ=false;
			} else {
				if (from.r===0 && from.c===7) blackCanCastleK=false;
				if (from.r===0 && from.c===0) blackCanCastleQ=false;
			}
		}
		// If a rook is captured from its starting square, update opposing castling rights
		if (to.r===7 && to.c===7 && board[to.r][to.c].c===BLACK) whiteCanCastleK=false;
		if (to.r===7 && to.c===0 && board[to.r][to.c].c===BLACK) whiteCanCastleQ=false;
		if (to.r===0 && to.c===7 && board[to.r][to.c].c===WHITE) blackCanCastleK=false;
		if (to.r===0 && to.c===0 && board[to.r][to.c].c===WHITE) blackCanCastleQ=false;

		if (toggleTurn) current = other(current);
	}

	function applyMove(from, to, { promo=null }={}) {
		const piece = board[from.r][from.c];
		const target = board[to.r][to.c];
		// identify if this is en passant or castling in the selected legal targets
		const chosen = legalTargets.find(m => m.r===to.r && m.c===to.c) || {};
		const isCastle = chosen.castle || null;
		const isEP = !!chosen.enPassant;
		makeMoveInternal({ from, to, promo, enPassant:isEP, castle:isCastle }, true);
		// update checks
		whiteInCheck = isKingInCheck(WHITE);
		blackInCheck = isKingInCheck(BLACK);
		// log move
		const notation = toAlgebraic(piece, from, to, { capture:(target.t!==EMPTY)||isEP, promo });
		appendMove(notation);
		// clear selection
		selected = null; legalTargets = [];
		// detect end conditions
		const theirColor = current;
		const hasAny = playerHasAnyLegalMove(theirColor);
		if (!hasAny) {
			if (isKingInCheck(theirColor)) {
				statusEl.textContent = `${theirColor===WHITE? 'White':'Black'} is checkmated. ${other(theirColor)===WHITE?'White':'Black'} wins!`;
				showCheckmate(other(theirColor));
			} else {
				statusEl.textContent = `Stalemate. Draw.`;
			}
		} else {
			updateStatus();
		}
		render();
	}

	function toAlgebraic(piece, from, to, { capture=false, promo=null }={}) {
		let s = '';
		if (piece.t !== TYPES.P) s += piece.t;
		if (capture) s += 'x';
		s += coordToAlgebraic(to.r, to.c);
		if (promo) s += '=' + promo;
		return s;
	}
	function appendMove(text) {
		const li = document.createElement('li');
		li.textContent = text;
		movesList.appendChild(li);
		movesList.scrollTop = movesList.scrollHeight;
	}

	function playerHasAnyLegalMove(color) {
		for (let r=0;r<8;r++) for(let c=0;c<8;c++) {
			if (board[r][c].t!==EMPTY && board[r][c].c===color) {
				const turnBackup = current; current = color; // ensure generation for that color
				const ms = generateLegalMoves(r,c);
				current = turnBackup;
				if (ms.length) return true;
			}
		}
		return false;
	}

	function isKingInCheck(color) {
		const k = findKing(color);
		return isSquareAttacked(k.r, k.c, other(color));
	}
	function findKing(color) {
		for (let r=0;r<8;r++) for (let c=0;c<8;c++) {
			if (board[r][c].t===TYPES.K && board[r][c].c===color) return { r, c };
		}
		return { r:-1, c:-1 };
	}

	function isSquareAttacked(r, c, byColor) {
		// pawns
		const dir = byColor===WHITE ? -1 : 1;
		for (const dc of [-1,1]) {
			const pr=r+dir, pc=c+dc;
			if (inside(pr,pc) && board[pr][pc].t===TYPES.P && board[pr][pc].c===byColor) return true;
		}
		// knights
		const nd = [[2,1],[2,-1],[-2,1],[-2,-1],[1,2],[1,-2],[-1,2],[-1,-2]];
		for (const [dr,dc] of nd) {
			const nr=r+dr,nc=c+dc; if (!inside(nr,nc)) continue;
			if (board[nr][nc].t===TYPES.N && board[nr][nc].c===byColor) return true;
		}
		// sliders: bishops/queens (diagonals)
		const diag=[[1,1],[1,-1],[-1,1],[-1,-1]];
		for (const [dr,dc] of diag) {
			let nr=r+dr,nc=c+dc;
			while (inside(nr,nc)) {
				const p=board[nr][nc]; if (p.t!==EMPTY) { if (p.c===byColor && (p.t===TYPES.B||p.t===TYPES.Q)) return true; break; }
				nr+=dr; nc+=dc;
			}
		}
		// sliders: rooks/queens (orthogonals)
		const ort=[[1,0],[-1,0],[0,1],[0,-1]];
		for (const [dr,dc] of ort) {
			let nr=r+dr,nc=c+dc;
			while (inside(nr,nc)) {
				const p=board[nr][nc]; if (p.t!==EMPTY) { if (p.c===byColor && (p.t===TYPES.R||p.t===TYPES.Q)) return true; break; }
				nr+=dr; nc+=dc;
			}
		}
		// king
		for (let dr=-1; dr<=1; dr++) for (let dc=-1; dc<=1; dc++) if (dr||dc) {
			const nr=r+dr, nc=c+dc; if (!inside(nr,nc)) continue;
			if (board[nr][nc].t===TYPES.K && board[nr][nc].c===byColor) return true;
		}
		return false;
	}

	function inside(r,c){ return r>=0&&r<8&&c>=0&&c<8; }

	function openPromotion(from, to, onChoose) {
		promotionOptions.innerHTML='';
		const color = board[from.r][from.c].c;
		const set = [TYPES.Q, TYPES.R, TYPES.B, TYPES.N];
		for (const t of set) {
			const btn = document.createElement('button');
			btn.className = 'promo-btn';
			btn.textContent = UNICODE[color][t];
			btn.addEventListener('click', () => { hidePromotion(); onChoose(t); });
			promotionOptions.appendChild(btn);
		}
		promotionModal.classList.remove('hidden');
	}
	function hidePromotion() { promotionModal.classList.add('hidden'); }

	function updateStatus() {
		const side = current===WHITE ? 'White' : 'Black';
		const check = (current===WHITE ? whiteInCheck : blackInCheck) ? ' - in check!' : '';
		statusEl.textContent = `${side} to move${check}`;
	}
})();
