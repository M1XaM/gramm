/**
 * App palette. Sourced from the Onest design tokens (surface / font /
 * interactive / border families). The dark palette is the default — both the
 * NativeWind class system (`dark:` variants) and the runtime `useColorScheme`
 * hook are pinned to 'dark' (see hooks/use-color-scheme.ts and app/_layout.tsx).
 *
 * Keep in sync with tailwind.config.js — `bg-surface dark:bg-surface-dark` and
 * the useThemeColor hook both resolve against this file.
 */

import { Platform } from 'react-native';

const tintColorLight = '#3C50E0';
const tintColorDark = '#5365E4';

export const Colors = {
  light: {
    text: '#1C2434',
    textMuted: '#546E7A',
    background: '#F5F8FA',
    surface: '#FFFFFF',
    surfaceContainer: '#EBF0F3',
    primary: '#3C50E0',
    onPrimary: '#FFFFFF',
    secondary: '#3B4C6B',
    muted: '#546E7A',
    outline: '#C1C3D7',
    outlineSecondary: '#E4E6E7',
    tint: tintColorLight,
    icon: '#3B4C6B',
    tabIconDefault: '#8E91A9',
    tabIconSelected: tintColorLight,
  },
  dark: {
    text: '#FFFFFF',
    textMuted: '#8E91A9',
    background: '#171E2B',
    surface: '#20293C',
    surfaceContainer: '#303F5D',
    primary: '#3C50E0',
    onPrimary: '#FFFFFF',
    secondary: '#8B9DC1',
    muted: '#8E91A9',
    outline: '#667EAD',
    outlineSecondary: '#37486B',
    tint: tintColorDark,
    icon: '#FFFFFF',
    tabIconDefault: '#8E91A9',
    tabIconSelected: tintColorDark,
  },
};

export const Fonts = Platform.select({
  ios: {
    /** iOS `UIFontDescriptorSystemDesignDefault` */
    sans: 'system-ui',
    /** iOS `UIFontDescriptorSystemDesignSerif` */
    serif: 'ui-serif',
    /** iOS `UIFontDescriptorSystemDesignRounded` */
    rounded: 'ui-rounded',
    /** iOS `UIFontDescriptorSystemDesignMonospaced` */
    mono: 'ui-monospace',
  },
  default: {
    sans: 'normal',
    serif: 'serif',
    rounded: 'normal',
    mono: 'monospace',
  },
  web: {
    sans: "system-ui, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif",
    serif: "Georgia, 'Times New Roman', serif",
    rounded: "'SF Pro Rounded', 'Hiragino Maru Gothic ProN', Meiryo, 'MS PGothic', sans-serif",
    mono: "SFMono-Regular, Menlo, Monaco, Consolas, 'Liberation Mono', 'Courier New', monospace",
  },
});
