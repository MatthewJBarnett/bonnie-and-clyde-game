# Working on this repository
- **The game is built in Unreal Engine 5.8. Read `docs/UNREAL.md` first.** The browser version is frozen. `docs/ARCHITECTURE.md` is only for the content format. `docs/DIMENSIONS.md` has scope and content rules.
- Several people and many agents work here at once. Check `docs/OWNERSHIP.md` before editing, and stay inside folders you own.
  To take something unclaimed, change its row and push that one-line commit first.
- Second contributor: work on your own branch (`<name>/<topic>`), `git pull --rebase origin main` often, and merge through pull requests.
- Before pushing: `npm run check`, and `node tools/export-data.mjs` if data or content changed. If you have Unreal, build the project too.
- Shared files (`src/core`, `src/main.js`, `tools`, `src/data/locations.js`, `docs/ARCHITECTURE.md`) change only by agreement; keep such changes small and separate.
- Never commit secrets: this repository is public.
