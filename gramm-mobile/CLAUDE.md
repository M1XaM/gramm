# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Scope

This file covers the **`gramm-mobile/`** sub-project only: the Expo / React Native client (and any backend code that gets added alongside it). The ESP32 firmware at the repo root (`../src/`, `../platformio.ini`, `../Makefile`) is out of scope here — do not touch it unless explicitly asked. If a root-level `CLAUDE.md` exists, it covers the firmware side.

Always run mobile commands from `gramm-mobile/`, not the repo root.

## Commands

```
npm install            # Install deps (do this first after a clone)
npm start              # expo start — opens the dev menu / QR code
npm run android        # expo start --android
npm run ios            # expo start --ios
npm run web            # expo start --web (output: static, see app.json)
npm run lint           # expo lint (ESLint via eslint-config-expo flat config)
npm run reset-project  # DESTRUCTIVE-ISH: moves app/, components/, hooks/,
                       # constants/, scripts/ into app-example/ and scaffolds
                       # a blank app/. Only run if the user explicitly asks
                       # to wipe the starter.
```

There is no test runner configured yet. If the user asks for tests, confirm which framework (Jest via `jest-expo` is the standard Expo choice) before scaffolding.

TypeScript is `strict: true` (`tsconfig.json`). There is no `npm run typecheck` script — run `npx tsc --noEmit` from `gramm-mobile/` when you want to verify types without starting the bundler.

## Architecture

### Routing — expo-router, file-based

Routes live under `app/`. Conventions that will bite if missed:

- **`app/_layout.tsx`** — root `Stack` navigator, wraps everything in a `@react-navigation/native` `ThemeProvider` whose value is driven by `useColorScheme()`. Anything that needs to be globally wrapped (providers, query clients, auth context) goes here.
- **`app/(tabs)/`** — route group (parentheses = group, no URL segment). `(tabs)/_layout.tsx` declares the `Tabs` navigator. The root layout pins `(tabs)` as the initial route via `unstable_settings.anchor = '(tabs)'`.
- **`app/modal.tsx`** — screen registered in the root stack with `presentation: 'modal'`.
- **Typed routes are enabled** (`app.json` → `experiments.typedRoutes: true`). After adding/renaming a route, restart the bundler so `.expo/types/` regenerates before relying on `Href` types.
- **React Compiler is enabled** (`experiments.reactCompiler: true`) — do not hand-add `useMemo`/`useCallback` as a reflex; the compiler memoizes. Only reach for manual memoization when you have a concrete reason.
- **New Architecture** (`newArchEnabled: true`) — Fabric + TurboModules. Any native module you pull in must support the new arch.
- URL scheme: `grammmobile://` (for deep links / OAuth redirects).

### Path alias

`@/*` maps to `./*` from `gramm-mobile/` (see `tsconfig.json`). Use `@/components/...`, `@/hooks/...`, `@/constants/...` for imports — avoid deep relative paths like `../../../hooks/...`.

### Theming — do not hardcode colors

All color usage flows through the theme system; raw hex strings in component code should be the exception.

- `constants/theme.ts` — single source of truth: `Colors.light`, `Colors.dark`, and a platform-switched `Fonts` object (iOS system-ui / serif / rounded / mono, web font stacks, sensible defaults elsewhere).
- `hooks/use-color-scheme.ts` / `use-color-scheme.web.ts` — the web variant defers to `'light'` until hydration to keep static rendering stable. Always import `useColorScheme` from `@/hooks/use-color-scheme`, never directly from `react-native`, so the web hydration behavior is preserved.
- `hooks/use-theme-color.ts` — resolves `{ light?, dark? }` prop overrides against the active scheme, falling back to a `Colors` key. This is the building block for `ThemedText` / `ThemedView`.
- New color tokens need to be added to **both** `Colors.light` and `Colors.dark` (TypeScript enforces this via `keyof typeof Colors.light & keyof typeof Colors.dark` in `useThemeColor`).

### Components

- `components/themed-text.tsx`, `themed-view.tsx` — prefer these over raw `<Text>` / `<View>` in screens so dark mode works automatically. `ThemedText` has variants: `default`, `title`, `defaultSemiBold`, `subtitle`, `link`.
- `components/ui/icon-symbol.tsx` + `icon-symbol.ios.tsx` — cross-platform icon. iOS uses native SF Symbols via `expo-symbols`; Android/web fall back to `MaterialIcons`. **New icons require adding an entry to the `MAPPING` object in `icon-symbol.tsx`** (SF Symbol name → Material Icons name) or the fallback silently renders nothing.
- `components/haptic-tab.tsx` — custom `tabBarButton` that fires `expo-haptics` on iOS. Keep using it in `(tabs)/_layout.tsx` unless intentionally removing haptics.

## Backend work

No backend code exists in this directory yet. When adding one:

- Confirm with the user where it should live before creating files. Likely options: a new top-level `gramm-backend/` sibling, a `server/` directory inside `gramm-mobile/`, or an external repo. Don't assume.
- API base URLs, keys, and any secrets belong in environment config (Expo's `expo-constants` + `EXPO_PUBLIC_*` env vars for client-safe values; never commit real secrets). Do not inline URLs into components.
- When the client starts making network calls, introduce a single fetch/query layer (e.g. one `lib/api.ts` or a React Query client set up in `app/_layout.tsx`) rather than scattering `fetch` calls across screens.

## Gotchas

- **Working directory**: `npm` commands must run inside `gramm-mobile/`. The repo root has no `package.json`.
- **`npm run reset-project`** deletes/moves significant scaffolding — never run it speculatively.
- **Starter code**: most files under `app/`, `components/`, `hooks/`, `constants/` are still Expo's `create-expo-app` template. Treat them as replaceable scaffolding, but preserve the theming and routing patterns described above when building real screens.
- **Reanimated**: `import 'react-native-reanimated'` in `app/_layout.tsx` is load-bearing — don't remove it. `react-native-worklets` is already installed and is the modern home for the worklet runtime.
- **Assets**: splash, icons, and adaptive icons are wired in `app.json`. Replacing them requires updating the paths there, not just dropping files in `assets/images/`.
