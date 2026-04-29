import { Pressable, View } from 'react-native';

import { DayCircle } from '@/components/day-circle';
import { ThemedText } from '@/components/themed-text';
import { IconSymbol } from '@/components/ui/icon-symbol';
import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';
import type { BrushingDay } from '@/lib/mock-brushing';

const WEEKDAYS = ['S', 'M', 'T', 'W', 'T', 'F', 'S'] as const;
const MONTH_NAMES = [
  'January', 'February', 'March', 'April', 'May', 'June',
  'July', 'August', 'September', 'October', 'November', 'December',
] as const;

type MonthViewProps = {
  year: number;
  /** 0-indexed month, like Date. */
  month: number;
  days: BrushingDay[];
  onPrev: () => void;
  onNext: () => void;
};

export const MonthView = ({ year, month, days, onPrev, onNext }: MonthViewProps) => {
  const leadingBlanks = new Date(year, month, 1).getDay();
  const colorScheme = useColorScheme();
  const iconColor = Colors[colorScheme].icon;

  const cells: (BrushingDay | null)[] = [
    ...Array.from({ length: leadingBlanks }, () => null),
    ...days,
  ];

  return (
    <View>
      {/* Month header with prev/next. */}
      <View className="flex-row items-center justify-between">
        <Pressable
          accessibilityRole="button"
          accessibilityLabel="Previous month"
          onPress={onPrev}
          className="p-2 rounded-full active:opacity-60"
        >
          <IconSymbol name="chevron.left" size={24} color={iconColor} />
        </Pressable>
        <ThemedText type="subtitle">
          {MONTH_NAMES[month]} {year}
        </ThemedText>
        <Pressable
          accessibilityRole="button"
          accessibilityLabel="Next month"
          onPress={onNext}
          className="p-2 rounded-full active:opacity-60"
        >
          <IconSymbol name="chevron.right" size={24} color={iconColor} />
        </Pressable>
      </View>

      {/* Weekday header. */}
      <View className="mt-3 flex-row">
        {WEEKDAYS.map((w, i) => (
          <View key={i} className="flex-1 items-center">
            <ThemedText className="text-xs font-semibold text-on-surface-muted dark:text-on-surface-muted-dark">
              {w}
            </ThemedText>
          </View>
        ))}
      </View>

      {/* Day grid. */}
      <View className="mt-2 flex-row flex-wrap">
        {cells.map((cell, i) => (
          <View
            key={i}
            className="items-center justify-center py-1.5"
            style={{ width: `${100 / 7}%` }}
          >
            {cell === null ? (
              <View style={{ width: 40, height: 40 }} />
            ) : (
              <DayCircle
                label={cell.day}
                morningSeconds={cell.morningSeconds}
                eveningSeconds={cell.eveningSeconds}
                size={40}
              />
            )}
          </View>
        ))}
      </View>
    </View>
  );
};
