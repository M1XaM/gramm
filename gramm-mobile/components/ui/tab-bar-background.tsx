import { BlurView } from 'expo-blur';
import { Platform, StyleSheet, View } from 'react-native';

import { useColorScheme } from '@/hooks/use-color-scheme';

/**
 * Liquid-glass tab bar background: translucent blur + a thin hairline tint so
 * the bar reads as a distinct surface over scrolling content. On platforms
 * where BlurView falls back to a solid color we still get a subtle tinted
 * overlay from the View layer.
 */
export function TabBarBackground() {
  const scheme = useColorScheme() ?? 'light';
  const tint =
    Platform.OS === 'ios'
      ? scheme === 'dark'
        ? 'systemUltraThinMaterialDark'
        : 'systemUltraThinMaterialLight'
      : scheme === 'dark'
        ? 'dark'
        : 'light';

  const overlay =
    scheme === 'dark' ? 'rgba(20,18,24,0.55)' : 'rgba(255,255,255,0.55)';

  return (
    <View style={StyleSheet.absoluteFill}>
      <BlurView
        intensity={Platform.OS === 'android' ? 60 : 80}
        tint={tint}
        style={StyleSheet.absoluteFill}
      />
      <View style={[StyleSheet.absoluteFill, { backgroundColor: overlay }]} />
      <View
        style={{
          position: 'absolute',
          top: 0,
          left: 0,
          right: 0,
          height: StyleSheet.hairlineWidth,
          backgroundColor: scheme === 'dark' ? 'rgba(255,255,255,0.08)' : 'rgba(0,0,0,0.08)',
        }}
      />
    </View>
  );
}
