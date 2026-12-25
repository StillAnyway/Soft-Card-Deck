# Soft-Card-Deck

A digital card table built with C++17 and SFML 2.6.1. The repository now contains:

- **Saat Aath (7-8)**: a complete human-vs-local-bot game with Quick Game, four-round Match, optional card exchange, special/ordinary sevens variants, and Normal/Easy bot difficulty.
- **Card Sandbox**: the original freeform keyboard-driven card sandbox, preserved from the first release.

No network, account, external AI service, or paid API is needed. The game runs fully offline.

---

## Prerequisites

- macOS (verified environment; Windows and Linux remain untested)
- CMake >= 3.29.3
- Conan 2 (this repository was built with Conan 2.3.1)
- Apple Clang / Xcode Command Line Tools
- SFML 2.6.1 is resolved by Conan (`conanfile.txt`); no separate SFML install is required

If you do not have a Conan profile yet:

```bash
conan profile detect
```

---

## Build, Test, and Run

From the repository root:

```bash
conan install . --output-folder=build --build=missing -s build_type=Release

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/build/conan_toolchain.cmake" \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DBUILD_TESTING=ON

cmake --build build --parallel
ctest --test-dir build --output-on-failure

# Run from any working directory after the build:
./build/SoftCardDeck
```

The build copies `assets/` (card art, card back, fonts, and the font license) next to the
executable. The application resolves assets relative to the executable with working-directory
fallbacks, so launching from `build/` or another directory works.

### Headless / Engine-Only Build

The rules engine and tests do not require SFML or a window:

```bash
cmake -S . -B build-headless \
  -DCMAKE_BUILD_TYPE=Release \
  -DSAAT_AATH_HEADLESS_ONLY=ON \
  -DBUILD_TESTING=ON
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure
```

### macOS SDK Note

Conan's generated toolchain can emit `CMAKE_OSX_SYSROOT=macosx`. `CMakeLists.txt` detects that
and resolves the full SDK path with `xcrun --show-sdk-path`. If your environment still needs an
explicit SDK during Conan install, use:

```bash
conan install . --output-folder=build --build=missing \
  -c "tools.apple:sdk_path=$(xcrun --show-sdk-path)"
```

---

## Starting a Game

1. Run `./build/SoftCardDeck`.
2. Choose **Play 7-8** on the main menu.
3. On Setup choose:
   - **Quick Game (one round)** or **Match (four rounds)**
   - **Easy** or **Normal** bot (Normal is the default)
   - **Standard: 7H & 7S top trumps** or **Ordinary sevens**
   - For Match: card exchange **Enabled** or **Disabled** (enabled by default)
4. Click **Start Game**.
5. If you are the caller, choose **Hearts, Spades, Clubs, or Diamonds** using only your five private cards. If the bot is the caller, it announces its choice without exposing its hand.
6. During Match exchange, when you are the winner, click one of the five face-down backs to pull and then click one of your other cards to return. When the bot is the winner it acts automatically with short non-blocking feedback.
7. Play all 15 tricks. The round result screen shows tricks, targets, signed deltas, match total, and the next action. In Match, open the final match result after round four.

### Default Rules Implemented

- **Deck**: exactly 30 cards: Hearts/Spades `A K Q J 10 9 8 7`; Clubs/Diamonds `A K Q J 10 9 8`. No jokers, no 2-6, no 7 of Clubs/Diamonds.
- **Quotas**: dealer target is 7 tricks; caller target is 8. `delta = tricks - target`. The caller leads the opening trick.
- **Special sevens (default)**: 7H and 7S are permanent top trumps, 7H highest then 7S. Their effective suit is always the called trump, including when led.
- **Ordinary sevens variant**: both sevens keep their printed suits and rank below 8.
- **Deal**: 5 private cards each; the caller calls trump; then each player gets 5 covered table cards under 5 exposed tops. Only private cards and exposed tops are playable. Playing an exposed top reveals its covered bottom only after the trick is resolved.
- **Following**: follow the lead's effective suit if possible across both private hand and exposed table row; otherwise any available card is legal. Cutting is optional; there is no obligation to beat the lead.
- **Win rule**: highest strength in the led effective suit wins unless a trump cuts. Off-suit non-trump cards cannot win by rank alone.
- **Scoring**: all 15 tricks are played. Positive delta wins the round; 7-8 is a draw. Match is four rounds with alternating dealer/caller roles and cumulative signed scores by player identity. Equal final totals are a draw.
- **Exchange**: in Match with exchange enabled, the previous round winner pulls one blind card per positive delta point from the loser's five-card hand, then returns one of the other five cards (the newly drawn card cannot be returned). Hands return to five after each exchange. Draws earn nothing; Quick Game has no carryover; nothing carries after the final match round.
- **First dealer**: randomized for each new game/match. Roles alternate on subsequent rounds.

### Controls

- **Mouse** is the primary control for 7-8. Legal cards are outlined green, the hovered playable card is gold, and illegal/unavailable cards are dimmed. Click private cards or exposed table tops to play.
- **Top bar**: `Rules` opens the rules page; `Menu` returns to the main menu and cancels pending bot actions.
- **Sidebar info / prompt**: shows roles, targets, tricks won, hand counts, current trump, match score, exchange count, trick status, and errors such as forced-suit messages.
- **Round/Match results**: mouse buttons for Play Again / Next Round / View Match Result / New Match / Menu.
- **Card Sandbox** (original keyboard controls):
  - `Left` / `Right`: browse faced-up deck
  - `F`: flip current faced-up card
  - `O`: flip whole faced-up deck
  - `Enter`: move faced-down current card to faced-up
  - `M`: move faced-up current card to faced-down
  - `R`: remove current faced-up card
  - `X`: restore removed cards
  - `S`: shuffle
  - `Esc` or **Back**: return to main menu

---

## Bot and Fairness

The bot is local and uses only `PlayerObservation` data: its own private hand, own exposed table tops, both players' exposed tops, public history/current trick, known exchange outcomes, public counts, scores, phase, and engine-supplied legal moves. It never receives hidden opponent cards, covered card identities, undealt ordering, or the deck RNG.

- **Normal**: scores trump selection from the initial five cards; follows with cheapest winning plays, discard preferences, and special-seven preservation; leads with public-information strength/master-card estimates, visible-threat avoidance, trump-control and table-reveal considerations.
- **Easy**: uniform random legal moves, trump suit, and exchange choices (return still respects the forbidden newly drawn card).
- Deck shuffle RNG and bot strategy RNG are separate. `Seed` hooks exist on `Game` and `Bot` for deterministic tests/debug; the GUI uses random entropy for normal play.

---

## Tests

`SaatAathTests` is a standalone C++ test executable registered with CTest. It compiles without
SFML and requires no window. It covers:

- 30-card deck membership and rule/rank comparisons for all trump suits
- Deal, trump call, full deal, wrong-caller rejection, forced-follow legality fixtures
- Effective-suit special sevens, ordinary-seven variant, cutting, off-suit discards
- Delayed stack reveal, pending-reveal redaction, final stack removal, next-leader rules
- Non-mutating invalid actions, out-of-order advance rejection, final trick and round result
- Scoring table, role alternation, four-round match cumulative scoring, draw match handling
- Exchange for deltas 1, 3, and 8 with both human and bot as winner/loser; invalid slots/returns; previously drawn card returnable later; anonymous observation checks; disabled exchange; Quick carryover rules
- Restart from every active phase
- Bot trump/return/follow heuristics, hidden-allocation invariance, observation redaction
- 1,000 seeded quick rounds per variant for each of random-vs-random, bot-vs-random (both roles), and bot-vs-bot
- Multi-round match simulations with exchange on/off and both seven variants
- Normal-vs-Easy balanced-role comparison (reported, never asserted as a fixed advantage)

The test binary prints failing seeds and invariant details for reproduction.

---

## Project Layout

```text
src/
  main.cpp                         app loop, resizable letterboxed 1200x850 view
  games/saat_aath/
    Types.h                        player, card, phase, observation, result types
    Rules.h/.cpp                   pure rules: deck, effective suit, strength, winner, scoring
    Game.h/.cpp                    authoritative state machine, exchange, observations, invariants
    Bot.h/.cpp                     Easy/Normal observation-only strategy
  views/
    App/App.*                      menu routing (Main Menu / Rules / 7-8 / Sandbox)
    shared/AssetCache.*            persistent textures/fonts, executable-relative asset lookup
    shared/UI.*                    text wrapping, panels, buttons
    SaatAath/SaatAathView.*        setup, board, exchange, results, timers, input
    SaatAath/RulesPage.*           rules/help page using active rule variant
    Sandbox/SandboxScreen.*        preserved original sandbox screen
    Card/, Deck/, Board/           original card sandbox views
  models/, constants/, utils/      original card sandbox model and helpers
assets/                            original PNG card artwork + abstract.png
assets/fonts/                      Roboto Regular/Bold and Apache-2.0 license
tests/SaatAathTests.cpp            standalone rules/engine/bot/simulation tests
```

### Design Decisions / Deviations

- The existing `SoftCardDeck::Rank`/`Suit` enums and card artwork are reused. Trick strength uses explicit rank-strength mapping, never enum ordinal order or UUID ordering.
- The new game uses a separate pure engine target (`SaatAathEngine`) and stable value-based card IDs; the original sandbox model/views are preserved separately.
- `Game::startGameWithDeck` is a deterministic fixture entry point used by tests/debug; normal UI startup uses `startGame` with random entropy.
- Exchange display history (`exchangeLog`) remains available for the round's feedback after active exchange state is cleared; no exchange action is accepted outside exchange phases.
- The match setup UI uses the required four rounds. The engine accepts a configurable positive match length so tests can reach and exercise match states deterministically.
- `CMakeLists.txt` uses an asset post-build copy so the built executable works from any directory. The original sandbox texture path `../assets/...` is routed through the shared cache resolver for the same reason.
- Hard-search AI is not implemented; Normal is a heuristic strategic bot as specified for the required scope.
- No save/resume across application restarts, networking, or extra card games are included.

---

## License and Artwork

- Project license: see `LICENSE`.
- Card artwork / card back: original repository `assets/*.png` reused.
- Fonts: `assets/fonts/Roboto-Regular.ttf` and `Roboto-Bold.ttf`, licensed under Apache 2.0; see `assets/fonts/Roboto-LICENSE.txt`.

### Game Docs

The original sandbox action reference remains on the repository Wiki:
[User inputs to trigger supported actions](https://github.com/DarkMenacer/Soft-Card-Deck/wiki/Available-Actions-and-Corresponding-Keys).
