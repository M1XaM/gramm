/**
 * Material Design 3 palette for the app. Keep in sync with tailwind.config.js —
 * tailwind classes (bg-surface dark:bg-surface-dark) and the useThemeColor hook
 * both resolve against this file.
 */

import { Platform } from 'react-native';

const tintColorLight = '#6750A4';
const tintColorDark = '#D0BCFF';

export const Colors = {
  light: {
    text: '#1D1B20',
    background: '#FEF7FF',
    surface: '#FFFFFF',
    surfaceContainer: '#F3EDF7',
    primary: '#6750A4',
    onPrimary: '#FFFFFF',
    secondary: '#625B71',
    muted: '#49454F',
    outline: '#79747E',
    tint: tintColorLight,
    icon: '#49454F',
    tabIconDefault: '#79747E',
    tabIconSelected: tintColorLight,
  },
  dark: {
    text: '#E6E0E9',
    background: '#141218',
    surface: '#1D1B20',
    surfaceContainer: '#211F26',
    primary: '#D0BCFF',
    onPrimary: '#381E72',
    secondary: '#CCC2DC',
    muted: '#CAC4D0',
    outline: '#938F99',
    tint: tintColorDark,
    icon: '#CAC4D0',
    tabIconDefault: '#938F99',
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
