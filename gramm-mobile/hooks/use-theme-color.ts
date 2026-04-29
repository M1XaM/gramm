/**
 * Resolves a `{ light?, dark? }` override against the active scheme, falling
 * back to a `Colors` token. The app is pinned to dark, but the override-aware
 * shape stays useful for one-off contrast tweaks.
 */

import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';

export const useThemeColor = (
  props: { light?: string; dark?: string },
  colorName: keyof typeof Colors.light & keyof typeof Colors.dark,
): string => {
  const theme = useColorScheme();
  const colorFromProps = props[theme];
  return colorFromProps ?? Colors[theme][colorName];
};
