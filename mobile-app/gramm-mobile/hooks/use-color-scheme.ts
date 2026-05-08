/**
 * App is pinned to dark mode. Both the runtime hook and the NativeWind
 * `colorScheme.set('dark')` call in app/_layout.tsx keep this consistent.
 */
export const useColorScheme = (): 'dark' => 'dark';
