import { useState } from 'react';
import { Pressable, View } from 'react-native';

import { ThemedText } from '@/components/themed-text';
import { IconSymbol } from '@/components/ui/icon-symbol';
import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';

type InfoHintProps = {
  /** Text revealed when the "?" is hovered (web) or tapped (touch). */
  text: string;
  size?: number;
};

/**
 * A small "?" icon that reveals a short hint. On web it shows on hover; on touch
 * it toggles on tap. The hint text sits to the left of the icon and wraps, so it
 * works inside right-aligned rows.
 */
export const InfoHint = ({ text, size = 16 }: InfoHintProps) => {
  const colorScheme = useColorScheme();
  const iconColor = Colors[colorScheme].icon;
  const mutedColor = Colors[colorScheme].muted;
  const [visible, setVisible] = useState(false);

  return (
    <View className="flex-row items-center gap-1" style={{ flexShrink: 1 }}>
      {visible && (
        <ThemedText
          className="text-xs"
          style={{ color: mutedColor, flexShrink: 1, textAlign: 'right' }}
          numberOfLines={3}
        >
          {text}
        </ThemedText>
      )}
      <Pressable
        accessibilityRole="button"
        accessibilityLabel={text}
        hitSlop={8}
        onHoverIn={() => setVisible(true)}
        onHoverOut={() => setVisible(false)}
        onPress={() => setVisible((v) => !v)}
      >
        <IconSymbol name="questionmark.circle" size={size} color={iconColor} />
      </Pressable>
    </View>
  );
};
