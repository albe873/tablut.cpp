export function RulesModal({ onClose }) {
  return (
    <div className="modal-backdrop" role="dialog" aria-modal="true" aria-labelledby="rules-title">
      <div className="modal rules-modal">
        <h2 id="rules-title">How to play</h2>

        <section>
          <h3>Goals</h3>
          <p>White wins by moving the king to any edge square.</p>
          <p>Black wins by capturing the king.</p>
        </section>

        <section>
          <h3>Special Squares</h3>
          <ul>
            <li>The throne is the king's starting square in the center.</li>
            <li>Camp squares are black pieces' starting positions.</li>
          </ul>
        </section>

        <section>
          <h3>Movements</h3>
          <ul>
            <li>White moves first.</li>
            <li>Pieces move like a rook in chess: any number of empty normal squares in straight lines.</li>
            <li>If the king leaves the throne, he cannot return in it.</li>
            <li>If a black piece goes from a camp square to a normal square, it cannot return to a camp square.</li>
          </ul>
        </section>

        <section>
          <h3>Captures</h3>
          <ul>
            <li>A piece is captured when trapped, by an enemy move, between two enemy pieces in opposite directions.</li>
            <li>Throne and camp are active squares, they behave like pieces of the opposite team.</li>
          </ul>
        </section>

        <section>
          <h3>King Capture exceptions</h3>
          <ul>
            <li>If the king is on the throne, to be captured needs to be surrounded by 4 enemy pieces.</li>
            <li>If the king is near the throne, to be captured needs to be surrounded by 3 enemy pieces.</li>
            <li>Like a normal piece in other positions.</li>
          </ul>
        </section>

        <section>
          <h3>Draw conditions</h3>
          <p>The game ends in a draw if the same board position occurs for the second time.</p>
        </section>

        <p className="rules-note">
          Note: this app follows the game logic required by the competition of AI tablut in UniBo. There are a lot of slightly different variants.
        </p>

        <div className="modal-actions">
          <button type="button" className="primary-action" onClick={onClose}>
            Close
          </button>
        </div>
      </div>
    </div>
  );
}
