# SAAT AATH (7–8) — Playable Human vs Bot

**Implementation brief for the personal coding agent**  
**Target project:** Soft-Card-Deck (C++ / SFML 2.6.1 / Conan / CMake)  
**Goal:** Deliver a complete, playable, offline desktop card game, not a design proposal or a mock-up.

## 0. Agent mandate

Implement the game in the existing repository. Inspect the current working tree first, preserve unrelated user changes, and reuse the existing artwork and card conventions. Work autonomously through the implementation, build, testing, and documentation. Do not stop after scaffolding. Make sensible engineering choices where this spec leaves flexibility; record deviations and unresolved problems in your handoff.

The player must be able to launch the application, select 7–8, choose trump when eligible, play legal cards against a competent computer opponent, finish all 15 tricks, see the result, and start another round without restarting the program. No online service, external AI model, paid API, or account should be needed. Prioritize functionality and correctness over visual extras.

## 1. Repository findings and integration requirements

The supplied `Soft-Card-Deck.zip` was inspected when preparing this brief. Its contents may be behind the live repository; reconcile with the current branch before changing anything.

| Existing file/component | Observed state / integration action |
|---|---|
| `CMakeLists.txt` | Project `SoftCardDeck`, CMake 3.29.3 minimum, explicit source list, `sfml::sfml` link target, generated Conan toolchain inclusion. Register new sources and tests. |
| `conanfile.txt` | SFML 2.6.1; CMakeDeps and CMakeToolchain. Stay on SFML 2.x for this task. |
| `src/main.cpp` | Hardcoded sample cards and freeform keyboard-driven board; no competitive game engine. Extract or wrap the current sandbox in its own screen and add a game selection screen. |
| `src/constants/Card_Constants.h/.cpp` | Existing `SoftCardDeck::Rank`, `Suit`, filename maps. Reuse the enums. `ACE` is declared first: enum ordinal comparisons are incorrect for trick ranking. |
| `src/models/Card/Card.h/.cpp` | `CardModel` holds rank, suit, face-up flag, UUID, image path. Accessors are non-const; paths assume `../assets/`. Adapt rather than tying rule logic to rendering or UUID. |
| `src/models/Deck/Deck.*` | Generic deque plus current-card iterator, mutable deck accessor and default-constructed shuffle engine. Not suitable as authoritative 7–8 state without changes. Use a separate value-based game deck and seeded RNG. |
| `src/models/Board/Board.*` | Three pointers to sandbox decks. Do not force private hands and table stacks into this model. |
| `src/views/Card/Card.cpp` | Loads `sf::Texture` from disk on every card draw. New mode needs a persistent texture cache. |
| `src/views/Board/`, `src/views/Deck/` | Existing sandbox renderers. Preserve behaviour; reuse where safe. |
| `assets/` | All required card faces and `abstract.png` (card back). No font was found in the supplied assets list; provide a redistributable font with its license or use an existing project font if now present. |
| `build/`, `.git/` in zip | Archive includes generated platform-specific files and repository metadata. Do not copy or commit them as implementation outputs. Reconfigure from source. |

Maintain the existing license. Prefer C++17 or the project's newer existing standard. Avoid unnecessary dependencies, frameworks or a full rewrite. Support the project's established macOS workflow first; do not claim Windows/Linux support unless verified.

## 2. Release scope and decisions

### Required playable v1

- Human vs local bot, one human and one computer only.
- **Quick Game:** a complete 15-trick round with results and Play Again.
- **Match:** four rounds, alternate dealer roles, track signed cumulative score, show final result. Card exchange enabled by default in this mode; allow turning it off before starting.
- Standard special-seven rules enabled by default; optional ordinary-seven variant in setup. If exposed, changing rules is allowed only before a new game/match.
- Bot difficulty: Normal (default) with strategic legal play. Easy (random legal actions) is useful for testing and can be exposed as an option. Hard search AI is a stretch goal.
- Mouse-controlled GUI, clear turn state, visible quotas and score, legal-card highlights, clear trump selection, rules/help, quit and return to menu. Keyboard shortcuts optional, not a substitute for mouse controls.
- Keep the existing card sandbox accessible via a menu entry.
- Tests, reproducible build instructions, and a short handoff.

These defaults are product choices, not universal household rules: four-round match length, deferred reveal timing, a random first dealer, and enabling the exchange variant for matches. There is no authoritative governing body for this family game. The underlying traditional rules follow the documented version at [Pagat — Saat-Aath](https://www.pagat.com/quotawhist/7-8.html). Regional variations exist. Implement the exact defaults below consistently rather than blending incompatible variants.

Out of scope: networking, multiplayer matchmaking, login, monetization, mobile port, voice, save/resume across application restarts, complex animation, or generative AI. Do not let optional enhancements delay a playable game.

## 3. Game rules contract

### 3.1 Cards and quotas

Use exactly 30 unique physical cards:

| Suit | Included printed ranks |
|---|---|
| Hearts | A, K, Q, J, 10, 9, 8, 7 |
| Spades | A, K, Q, J, 10, 9, 8, 7 |
| Clubs | A, K, Q, J, 10, 9, 8 |
| Diamonds | A, K, Q, J, 10, 9, 8 |

No jokers, 2–6, 7 of clubs or 7 of diamonds. Dealer quota = 7; other player (caller/cutter) quota = 8. Each player plays exactly 15 cards per round. The first dealer is randomized (injectable for tests); subsequent rounds alternate roles even after a draw. The caller leads the opening trick.

### 3.2 Effective suit and strength

Default rule: 7 of hearts and 7 of spades are permanent top trumps, in that order. Their effective suit is the chosen trump suit, not necessarily their printed suit. Ordinary-seven variant: both have their printed suits and rank below 8.

```text
rankStrength(ordinary): A=14 K=13 Q=12 J=11 10=10 9=9 8=8 7=7
rankStrength(special):  7H=16 7S=15; all others as above
isTrump(card) = effectiveSuit(card) == selectedTrump
```

For example with diamonds as trump, the two special sevens outrank AD, and all diamond trumps outrank off-suit cards. Never mutate the printed suit or artwork. Use effective suit for both move legality and winner calculation, including when a special seven is the lead card.

### 3.3 Setup and deal

1. Shuffle the full 30-card deck with `std::shuffle` and a persistent `std::mt19937` (or equivalent). Seed once from random entropy for normal play; permit an explicit seed for deterministic tests/debug. No user cut gesture is necessary; shuffle represents the cut/deal.
2. Deal 5 private cards per player, e.g. alternate caller/dealer. Only the owner knows their hand. Keep the other 20 cards undealt.
3. If this is a subsequent match round with an earned exchange advantage, resolve all exchanges now (section 3.7).
4. Caller chooses one of the four suits using only the initial hand after exchanges. No table cards have been exposed yet. Dealer does not choose.
5. Deal five covered table cards per player, then one exposed card above each. Use five fixed-index stacks for each player. No draw pile remains.
6. Each player has 5 private cards, 5 exposed cards, and 5 covered cards. Only the private hand and exposed tops are currently playable by that player. Covered cards are secret to both until revealed.

Initial deal counts after step 2: 5 + 5 + 20 undealt. After step 5: 15 + 15; ten available moves for the first leader. Never expose the bot's private cards, even during trump selection or exchange.

### 3.4 Legal moves and trick resolution

A trick has exactly one card from each player. A leader may choose any available owned card. A follower must match the lead's effective suit whenever possible across **both** the private hand and exposed table row. If there is no available match, any available card is legal; cutting with trump is optional. There is no obligation to beat the leading card when following suit.

A covered card is never available, even if its suit would match. A player cannot play another player's card, a removed card, a covered card, or a second card in the same trick.

```text
legalMoves(player):
  if phase/turn does not permit player to play: return []
  available = own private cards + own exposed table cards
  if there is no lead: return available
  same = filter available by effectiveSuit(card) == effectiveSuit(lead)
  return same if same is nonempty else available

winner(lead, follow):       # assumes legal moves already validated
  if effectiveSuit(lead) == effectiveSuit(follow):
    return owner of card with greater strength
  if isTrump(follow): return follower
  return leader
```

Use one shared rules implementation for engine, bot and UI. Invalid actions return an error and leave state unchanged. The winner takes both cards, increments their trick count once, and becomes next leader. A higher off-suit non-trump cannot win simply because of rank.

### 3.5 Table stacks and reveal timing

Every stack starts as an exposed top over a covered bottom. Playing its exposed card removes it immediately, leaving the bottom pending reveal if present. Wait until both players have committed their cards and the current trick has been adjudicated; then reveal any pending bottoms together before the next legal-move query. This is a supported delayed-reveal timing choice that ensures the bot and human receive new public information at the same stage.

The newly revealed card becomes the playable top of that same stack. Playing it later empties the stack. Do not refill stacks or add cards to the private hand. Fixed stack indices remain stable for rendering. A top that has a pending reveal is visually empty/covered and not clickable until reveal.

### 3.6 Round and match scoring

At 15 completed tricks, both players must be out of cards. Calculate `roundDelta[player] = tricksWon[player] - quota[player]`. A positive delta wins, zero for both is a round draw. The deltas always sum to zero. Do not end a round as soon as someone reaches their quota: the margin matters.

| Dealer tricks | Caller tricks | Dealer delta | Caller delta | Outcome |
|---:|---:|---:|---:|---|
| 7 | 8 | 0 | 0 | Draw |
| 8 | 7 | +1 | -1 | Dealer wins |
| 10 | 5 | +3 | -3 | Dealer wins |
| 6 | 9 | -1 | +1 | Caller wins |
| 0 | 15 | -7 | +7 | Caller wins |
| 15 | 0 | +8 | -8 | Dealer wins |

In a match, accumulate signed deltas for each identity (human/bot), not for each role. Show rounds completed, per-round quotas and results, running match total, and the final winner after round four. Equal final totals mean a drawn match; no automatic tiebreaker. Quick Game Play Again starts a fresh independent round with swapped roles if continuing the same session, no exchange carryover and no cumulative match score. New Match resets everything and randomizes the first dealer.

### 3.7 Optional next-round card pulling (required in Match when enabled)

If a player finishes with positive delta `k`, they may take `k` blind cards in the following round, giving one card back after each take. The other player is the loser. The roles still alternate independently of this advantage. Carryover comes only from the immediately preceding round, not cumulative match score. Draws produce no advantage. No exchange occurs after the final match round.

Implementation protocol, after dealing 5 private cards each and before trump selection:

- Display five anonymous backs representing the loser's hand, shuffled/reordered afresh before each pull. Random reordering by the engine is an acceptable digital substitute for the loser's manual rearrangement; do not expose rank/suit to the puller.
- Winner selects one back (bot uses its own RNG). The selected card transfers to the winner, who now sees 6 private cards; loser temporarily has 4.
- Winner selects one of the other five cards to return. The newly drawn card is forbidden as the return choice. After return both have 5. The loser may see their returned card, never the remainder of the winner's hand.
- Decrement exchanges remaining after the return, not the pull. Repeat until zero. Cards can be drawn again in later pulls after being returned in an earlier exchange; do not cap `k` at five (maximum 8).
- When human is the loser, show their own hand and explain the bot's exchange; allow a short display of the removed and returned cards. When human is winner, explicitly request pull and then return clicks. When the bot is winner, automate both decisions with short nonblocking UI feedback.
- Clear exchange state before trump selection; no extra actions during exchange.

Bot return heuristic before trump is known: estimate value from permanent sevens, high ranks, suit concentration and likely trump. Never use a trump suit not yet called or information about the undealt cards. An exchange may force a bad return; that's legal.

## 4. Proposed code architecture

Use the existing namespace and adjust names to match repository conventions. The following is a suggested file layout, not a requirement to create dozens of tiny files:

```text
src/
  main.cpp                          # screen routing / shared event loop
  games/saat_aath/
    Types.h                         # PlayerId, CardId, Card, Move, Config, Phase
    Rules.h / Rules.cpp             # deck, effective suit, strength, legality, winner
    Game.h / Game.cpp               # authoritative round/match state and transitions
    Bot.h / Bot.cpp                 # strategy using observation only
  views/SaatAath/
    SaatAathView.h / .cpp           # screen layout, hit tests, drawing
  views/shared/
    AssetCache.h / .cpp             # persistent textures/font and resource paths
  ... existing sandbox files ...
tests/
  SaatAathTests.cpp                 # standalone executable/CTest
```

Use `SoftCardDeck::Rank` and `Suit`. Give every physical card a stable value identity, e.g. canonical deck index 0–29 or `(rank,suit)`, because there is one of each combination. Do not use enum numeric order as strength or a potentially unstable UUID/iterator as an array index. Keep game state independent of SFML, filesystem and real-time UI. A pure engine target should compile and test without opening a window.

Suggested model:

```cpp
// Illustrative interfaces; adapt to the actual project and C++ standard.
enum class PlayerId { Human, Bot };
enum class Phase {
    Idle, ExchangePull, ExchangeReturn, ChooseTrump,
    AwaitLead, AwaitFollow, TrickComplete, RoundOver, MatchOver
};
struct Card { Rank rank; Suit suit; /* stable CardId */ };
struct TableStack { std::optional<Card> top, bottom; };
struct PlayerState {
    std::vector<Card> hand;
    std::array<TableStack, 5> table;
    int tricksWon = 0;
};
struct Move {
    // Player, source (hand or table), stable CardId, optional stack index.
};
```

Authoritative state also holds config, phase, dealer/caller, current actor/leader, optional trump, undealt cards, current trick, pending reveals, won-trick cards/history, exchange state, round count, per-player match score and seed/RNG. Avoid raw pointers into resizable containers; expose snapshots or references with documented lifetimes. Use stable card IDs for click commands, not transient hand indices alone.

Public engine API should support equivalent operations:

```text
startGame(config, seed?, firstDealer?)
startNextRound() / restartGame()
chooseTrump(actor, suit) -> Result
legalMoves(actor) -> list<Move>
play(actor, Move) -> Result
advanceAfterTrick() -> Result
pullCard(actor, anonymousSlot) -> Result
returnCard(actor, cardId) -> Result
observationFor(actor) -> PlayerObservation
roundResult() / matchResult()
```

Each action validates phase, actor, ownership, card ID, source and applicable rule before any mutation. Prefer a single authoritative controller; neither UI nor bot directly edits hands, score, phase or trick state. Handle `TrickComplete` explicitly: display both played cards and winner, then resolve pending reveals, archive trick and advance on a timer or explicit continue. Score increments exactly once, no matter how many render frames occur. Transition to `RoundOver` after the final completed trick, and to `MatchOver` once the final round summary has been acknowledged (or equivalent single screen). Never let a new move through while a completed trick is on display.

### 4.1 State flow

```mermaid
flowchart TD
    A[New round: deal private hands] --> B{Exchange owed?}
    B -->|Yes| C[Blind pull and return]
    C -->|More| C
    C -->|Done| D[Caller selects trump]
    B -->|No| D
    D --> E[Deal table stacks]
    E --> F[Leader plays]
    F --> G[Follower plays legally]
    G --> H[Score trick and display winner]
    H --> I[Reveal pending bottom cards]
    I --> J{15 tricks complete?}
    J -->|No| F
    J -->|Yes| K[Round result]
    K -->|Next round| A
    K -->|Match finished| L[Final match result]
```

### 4.2 Invariants

- At any time each of the 30 card identities exists in exactly one authoritative zone: undealt, either hand, either table, current trick or captured cards. A pending reveal flag is metadata, not an extra card. Historical/display copies are not authoritative zones.
- After full deal, no undealt cards. Each completed trick contains exactly two distinct cards. Captured cards total `2 * completedTricks` after archival; while displaying a scored current trick, count it in the current trick zone instead of duplicating it.
- `human.tricksWon + bot.tricksWon == number of adjudicated tricks` throughout play.
- Each player has played precisely one card for every completed trick (plus at most one committed card in an unresolved trick).
- Table stack bottom cannot become playable before reveal. An empty stack has neither top nor bottom.
- Every play phase has at least one legal move for the current actor until completion. Never silently skip a turn.
- Round signed deltas sum to zero. Roles alternate exactly once per next round. Rules/config remain fixed during a match.
- Invalid commands must be nonmutating. Check invariants in debug builds and simulation tests.

## 5. Bot design — a fair computer opponent

### 5.1 Information boundary (mandatory)

Pass a `PlayerObservation` to strategy code, not `Game&` or complete round state. It may contain:

- Bot's private cards, bot exposed table cards and presence/count of bot covered cards, opponent exposed cards and anonymous hidden counts.
- Public played-card history, current trick, selected trump (only once announced), role, target, scores, phase, legal moves.
- Exchange cards the bot legitimately saw and the public outcomes of actions, if useful.

It must not contain opponent hidden ranks/suits, own covered card identities, undealt ordering, opponent selection before commitment, engine seed/RNG state, or indirect identifiers revealing any of these. During exchange, anonymous pull positions contain no card IDs. Use separate strategy RNG and deck RNG. The same redaction principle applies to the human UI, logs and tooltips. A perfect-information solver is not an acceptable substitute for a fair AI.

### 5.2 Trump selection

Before table cards are exposed, score each candidate suit from the caller's five known cards. Exclude permanent sevens from printed-suit counts because they are trump regardless of selection. Favor suit length and high ranks; optionally consider off-suit winners. Starter heuristic (adjust if tests show poor play): `3 * count + sum((strength - 7) / 3.0)` over ordinary cards of that candidate suit. For the ordinary-seven variant include ordinary sevens normally. Resolve ties consistently or using bot RNG. If all candidates tie, still pick one of the four suits.

### 5.3 Normal difficulty strategy

Always start from the engine-provided legal moves. Never create a move by guessing card ownership. Use effective suits/rank and the same winner comparator used by the engine.

When following:

1. Identify legal cards that win the current trick.
2. Prefer the cheapest winner, taking into account preserving valuable trumps and whether playing a table top unlocks a covered card. If several cheap winners exist, prefer revealing a new card.
3. If unable to win, discard a low-value card, preferring non-trumps and table cards that reveal another card. Never spend a special seven unnecessarily.
4. If void and cutting is possible, usually take the trick with a small trump; sometimes conserve a high trump based on quotas, remaining cards and known public threats. For the final trick, always take a win when legal.

When leading:

- Estimate each candidate's likely winning strength from public known cards and unplayed ranks, without reading hidden state. A card with no remaining higher card in its suit is valuable but can still be cut if it is not trump.
- Favor strong non-trump leads, useful table reveals, and selected trump leads when the bot has a strong trump holding or can draw out opponents' trumps. Preserve top trumps when weaker plays suffice.
- Avoid obvious losses to a visible superior opposing card when a better lead exists. A low probe can be sensible when likely losers remain or revealing a bottom is valuable.
- Weight guaranteed winners more highly late in a round or when a quota/overtrick is at stake. Continue seeking overtricks after quota is met.

A practical implementation may use a small scoring function with deterministic tie breaks and a reveal bonus (e.g. one rank point). Document the actual heuristic and test it on known positions. Easy mode uses uniform random selection from legal moves; for trump it may choose a random suit or reuse normal heuristic. Bot must never stall if only one legal move exists.

### 5.4 Optional advanced AI (only after playable release)

Implement sampled hidden-card determinizations from the observation and remaining deck, using information-set Monte Carlo rollouts or similar. Sample unknown allocations consistently with public counts, known transfers and valid observations; void inferences at earlier tricks can change when covered cards are revealed. Do not peek at actual hidden cards. Score sampled plays by expected trick delta (or match objective), use a fixed computation budget, and ensure the GUI remains responsive. Difficulty levels should change strategy quality, not fairness or deck distribution. No claim that Normal is optimal is required.

## 6. UI and interaction requirements

Use existing PNG artwork. Keep a simple traditional card-table aesthetic: dark green/neutral felt, clear contrast, a central trick area, human lower half, bot upper half. Start around 1200x850 logical pixels (or adapt to existing window); support resizing without overlap. Fit cards proportionally and map mouse coordinates through the active SFML view. Use visible text for suit names if the selected font lacks suit glyphs.

```text
+-------------------------------------------------------------+
| 7–8   Round 2/4   Trump: Diamonds     Menu / Rules           |
| BOT   Dealer / Target 7   Won 3     Match score -1           |
|                [back][back][back][back][back]               |
|           [face] [face] [face] [face] [face]                |
|            each face may cover one hidden card              |
|                                                             |
|                [lead card]   [reply card]                  |
|               Trick 7 of 15 | Your turn                     |
|                                                             |
|           [face] [face] [face] [face] [face]                |
|                [hand][hand][hand][hand][hand]               |
| YOU   Caller / Target 8    Won 3     Match score +1           |
+-------------------------------------------------------------+
```

Illustrative positions only. When cards are used, show actual remaining private count and stack occupancy, not five permanent cards. Opponent private faces and both players' covered faces are never rendered. Covered stacks can show an offset card back, reveal animation optional. The special sevens retain their printed artwork but have a clear top-trump marker or explanatory tooltip.

Screen flow:

- Main menu: Play 7–8, Card Sandbox, Rules, Quit.
- Setup: Quick Game / Match, difficulty, special-seven setting, exchange setting (match only), Start, Back. Default to Normal and standard special sevens.
- Deal/trump: show roles, quotas and own initial cards; four clear suit buttons when human is caller. When bot calls, announce the choice without leaking its hand. Show table cards only after the call.
- Exchange (when applicable): clear prompt, anonymous selectable backs for pulling, own hand for returning, remaining count. Disable irrelevant interactions.
- Play: highlight legal hand and exposed-table cards; dim illegal cards but preserve readability. On mouse click, send exactly one play command with stable identity. Explain illegal suit attempts (e.g., 'Follow spades if you can'). Show who led and who won each trick, current quota progress and trump throughout. Do not change trump after the call.
- Round result: both trick totals and quotas, signed deltas, clear win/loss/draw, next round/Play Again, menu. Show earned exchange count in a continuing match.
- Match result: total signed scores, four-round breakdown, winner/draw, New Match, menu.
- Rules/help: short instructions about 7/8 targets, two sevens, following suit, stack reveal, and exchanges. Use the chosen rule variant.

Use a nonblocking update loop (`sf::Clock` or equivalent), e.g. bot thinks/plays after 350–650 ms and trick remains visible for ~700–1000 ms. These durations are UI choices, not game rules. Keep window close, resize and menu actions responsive. Never call `sleep` in the event/render loop. Gate input by phase; guard double-clicks, held buttons, stale scheduled actions after restart, and actions during bot turns. Cancel pending actions on navigation/restart. Render each state every frame without applying game mutations in the render function.

Asset handling: cache card textures once per path, keep textures alive as long as sprites reference them, and load font once. Resolve assets independently of working directory (e.g. copy assets alongside build output with CMake and resolve executable-relative assets or use an explicit resource root with fallbacks). Existing `../assets/` only works for a particular launch directory. If assets fail, display a useful path/error and a text-card fallback where feasible; don't silently render an empty table. Include any new font license and avoid copying proprietary assets.

## 7. Parallel work plan

If your agent supports multiple workers, divide the work by ownership. Agree on the shared `Types`, `Rules` and `Game` interfaces first. Use separate branches/worktrees or explicit nonoverlapping files, and assign one integrator to `main.cpp` and `CMakeLists.txt` to avoid conflicts.

| Workstream | Ownership | Deliverable |
|---|---|---|
| A — Rules/engine | `src/games/saat_aath/Types`, `Rules`, `Game` | State machine, dealing, legal play, score, exchange and observations. |
| B — Bot | `Bot.*` | Easy/Normal strategy, trump choice, exchange policy, fairness tests. Develop using mocked observation fixtures while A builds. |
| C — GUI/assets | `views/SaatAath`, shared cache | Menu, selection, board, clickable moves, results, timers. Develop against fixture observations/interfaces. |
| D — Tests/build | `tests/`, integration docs, agreed build edits | Rule cases, randomized simulations, CTest registration and clean build instructions. |

Integration order: freeze API, land engine and tests, wire bot, wire screen, integrate menu/CMake, run complete tests and smoke play. Do not overwrite parallel work. If only one agent is available, implement in the same order. Prioritize a full Quick Game before match/exchange UI, then complete all required v1 functionality. Keep the branch buildable whenever practical.

## 8. Acceptance tests

Add automated tests using a lightweight test harness or existing framework. Use explicit expected results, fixed deck fixtures and seeded randomness; no reliance on graphics or arbitrary wall-clock delays. Ensure tests actually fail on mismatches in Release builds (plain `assert` is compiled out with `NDEBUG`).

### Core rules cases

| Case | Input / condition | Expected |
|---|---|---|
| Deck construction | Build full game deck | 30 unique cards; exact membership above. |
| Deal phase | Start fixed-seed round | 5 private each, 20 undealt; trump not set; no exposed cards. |
| Full deal | Caller sets trump | 15 cards each; 10 playable for leader; no undealt. |
| Wrong caller | Dealer attempts trump selection | Rejected without mutation. |
| Ordinary ranking | AD leads, KD follows; hearts trump | AD wins. |
| Cutting | AS leads, 8D follows; diamonds trump, follower void | 8D wins. |
| Off-suit discard | 8C leads, AH follows; diamonds trump | 8C wins. |
| Special order | 7S leads, 7H follows; any trump | 7H wins. |
| Special vs ace | AD leads, 7S follows; diamonds trump | 7S wins. |
| Effective lead suit | 7H leads; clubs trump; follower has 8C | Follower must play an effective club, not a printed heart. |
| Printed suit exception | AS leads; clubs trump; follower has only 7S among printed spades | Follower is void in effective spades; may play any available card. |
| Follow private | AS leads; follower has 8S in hand, 7H exposed; diamonds trump | Only spades legal; no special-seven cut. |
| Follow table | AS leads; follower has 8S exposed, no hand spades | Must play exposed spade. |
| Covered suit irrelevant | AS leads; follower's only ordinary spade is covered | Any exposed/private card legal. |
| No compulsory winning | AS leads; follower has KS and 8S | Both legal, even though both lose. Also test lower legal card when a winning card exists. |
| Optional cutting | AS leads; follower void, has 8D and 8C; diamonds trump | Both legal. |
| Ordinary-seven variant | AH leads, 7H follows; clubs trump | AH wins; 7H is heart, not trump. |
| Reveal | Leader plays top with covered bottom | Bottom remains hidden until both cards committed and trick adjudicated; then becomes top. |
| Final stack removal | Play revealed bottom | Stack empty; no extra card created. |
| Next leader | Follower wins | Same follower leads following trick. |
| Illegal click | Opponent card, hidden card, wrong phase, repeated card or wrong suit | Reject; no score/turn/zone changes. |
| Final trick | Complete trick 15 | All cards captured, no playable cards, round result once. |
| Scores | Dealer wins 10, caller wins 5 | +3 / -3; three exchanges earned if enabled. |
| Role alternation | Start next round after win or draw | Previous caller becomes dealer; quotas swapped. |

Also test rank comparison for all included cards and trump suits, including hearts/spades trump. Test out-of-order `advanceAfterTrick`, repeated result acknowledgement, and restart from every active phase.

### Exchange and match cases

- Draw 7/8 produces no exchange. Disabled variant produces none even on win. Quick Game has no carryover.
- Positive delta 1, 3 and 8: exactly that many pulls and returns; hands temporarily 6/4 then 5/5, deck identities conserved. Test human and bot as both winner/loser.
- Just-pulled card cannot be returned, but a different card previously received may be returned in a later exchange. Check invalid slots and return actions are nonmutating.
- Anonymous positions reveal no hidden IDs before pull. Trump selection occurs only after final exchange. No exchange is granted beyond last match round.
- Four rounds alternate roles; cumulative signed deltas follow player identity and produce correct win/loss/draw. New match resets score, round counters and exchange state.

### Bot and simulation cases

- In fixed observations bot selects only supplied legal moves; cheapest winning response preferred in a simple fixture; losing hand discards weak card; special-seven ranking respected. Trump choice is one valid suit using only initial hand.
- Construct two full states with identical bot observations but different hidden allocations. With identical bot RNG state, actions must match; strategy interface must not accept full state.
- Verify no hidden cards appear in human/bot observations, including setup, pending reveal and exchange. History may include only legitimately public/known identities.
- Run at least 1,000 seeded full rounds of legal random-vs-random and bot-vs-random/bot-vs-bot across both seven variants. Check conservation, legal moves, bounded termination, exactly 30 plays/15 tricks, score invariants, and no deadlock. Add multi-round simulations with exchanges enabled and disabled. Record failing seeds to reproduce.
- Randomized tests need not prove bot wins at a specific percentage; report results if useful, never hard-code a favorable shuffle or bot advantage. Compare Normal against Easy over balanced roles to assess whether improvements are useful.

### Manual smoke checklist

- [ ] Clean build launches from documented directory; card and font assets load correctly.
- [ ] Main menu opens 7–8 and still opens the original sandbox.
- [ ] Start a Quick Game as caller and as dealer; verify trump call and initial hand/table visibility.
- [ ] Click cards from private hand and table; try an illegal play; verify correct feedback and reveal timing.
- [ ] Finish a full 15-trick round against bot; verify outcome and score; play again without restart.
- [ ] Complete a four-round match with exchange; verify role alternation, both exchange roles and final tally. Use a debug seed/fixture if needed to force exchange conditions.
- [ ] Resize, double-click, navigate back, restart during bot delay, and close window; no crashes/stale moves.
- [ ] Verify no visible opponent hand or covered card identity leaks. Check keyboard sandbox controls still work.
- [ ] If GUI cannot run in the agent environment (headless/no display), report that explicitly, run engine tests and build, and give exact manual verification steps. Do not claim a GUI smoke test was performed when it was not.

## 9. Build and run

Inspect the live repo's presets/toolchain before choosing commands. The archive's original README uses Conan 2-style installation and a `build/` directory on macOS. A representative clean configuration from repository root (adjust paths if current generators differ):

```bash
# If no suitable Conan profile exists yet:
conan profile detect

conan install . --output-folder=build-saat-aath --build=missing -s build_type=Release
cmake -S . -B build-saat-aath \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/build-saat-aath/conan_toolchain.cmake" \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DBUILD_TESTING=ON
cmake --build build-saat-aath --parallel
ctest --test-dir build-saat-aath --output-on-failure
# Use the final documented resource lookup/launch convention:
(cd build-saat-aath && ./SoftCardDeck)
```

These commands are a proposed workflow, not commands verified against a newly implemented game. Check generator paths, existing `include()` of the toolchain and target linkage; avoid redundant/inconsistent toolchain inclusion. Keep Conan/SFML compatible. Do not delete an existing user's build directory. Ignore new build artifacts in version control. If practical, expose an engine-only CMake option for headless tests that does not require SFML discovery; otherwise clearly document test dependencies. Add `include(CTest)` / `add_test` and compile tests against the same rules engine used by the executable. Add warnings for new code where reasonable; run sanitizers if supported without disrupting the build.

## 10. Definition of done / agent handoff

The task is complete when all of the following are true:

1. Actual source changes are present in the repo; the user can build and launch a real game window.
2. A human can play through a full round with the computer as either role; all cards and scores behave per the rules contract.
3. Four-round match, exchange and selected rule variants work; replay and menu navigation work; existing sandbox is not lost.
4. Bot is local, legal, responsive, non-cheating and makes sensible Normal moves.
5. Automated rule and simulation tests pass, or exact failures/environment blockers are documented. GUI verification status is stated accurately.
6. README describes prerequisites, exact build/run/test steps, controls, gameplay and the default rule variant. Include screenshots only if actually captured; do not substitute a mock-up for functionality.
7. Report changed files, design decisions, build/test commands and results, known limitations, and how to start a match. If work cannot be finished due to a genuine environment blocker, leave the implementation in the most usable state and identify the exact remaining work; no unsupported completion claims.

Do not expand into additional card games until this one is playable. Keep the engine reusable enough for future trick-taking games, but do not over-engineer a generic framework now.

## 11. References and provenance

- Traditional rule reference: [Pagat — Saat-Aath (7–8)](https://www.pagat.com/quotawhist/7-8.html), including special sevens, quotas and next-deal exchange variant.
- Additional game description: [Seven Eight rules](https://card-games.wonderhowto.com/how-to/play-card-game-seven-eight-0122398/).
- Repository findings: inspected source files and asset listing from user-supplied `Soft-Card-Deck.zip`. The spec writer did not modify or compile that project. The architecture, four-round match length, bot heuristics, UI design, testing plan and implementation commands above are proposed engineering choices for this requested release, not claims about existing functionality.
