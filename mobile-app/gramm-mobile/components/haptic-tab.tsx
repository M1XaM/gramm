import { BottomTabBarButtonProps } from '@react-navigation/bottom-tabs';
import { PlatformPressable } from '@react-navigation/elements';
import * as Haptics from 'expo-haptics';

export const HapticTab = (props: BottomTabBarButtonProps) => (
  <PlatformPressable
    {...props}
    onPressIn={(ev) => {
      if (process.env.EXPO_OS === 'ios') {
        // Soft haptic feedback when pressing down on a tab.
        Haptics.impactAsync(Haptics.ImpactFeedbackStyle.Light);
      }
      props.onPressIn?.(ev);
    }}
  />
);
