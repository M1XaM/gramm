import { BlurView } from 'expo-blur';
import { Platform, StyleSheet, View } from 'react-native';

/**
 * Liquid-glass tab bar background: translucent blur + a thin hairline tint so
 * the bar reads as a distinct surface over scrolling content. The app is
 * pinned to dark, so we tune the tint and overlay for the dark palette.
 */
export const TabBarBackground = () => {
  const tint = Platform.OS === 'ios' ? 'systemUltraThinMaterialDark' : 'dark';
  const overlay = 'rgba(23, 30, 43, 0.72)';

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
          backgroundColor: 'rgba(255,255,255,0.08)',
        }}
      />
    </View>
  );
};
