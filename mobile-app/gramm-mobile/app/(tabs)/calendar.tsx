import { useMemo, useState } from 'react';
import { ScrollView, View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { DayCircle } from '@/components/day-circle';
import { MonthView } from '@/components/month-view';
import { ThemedText } from '@/components/themed-text';
import { Card } from '@/components/ui/card';
import { useBrushingMonth } from '@/hooks/use-brushing-history';

type LegendRow = { label: string; morning?: number; evening?: number };

const legend: LegendRow[] = [
  { label: 'Missed', morning: 0, evening: 0 },
  { label: 'Under 1 min', morning: 20, evening: 20 },
  { label: '1–1:30', morning: 70, evening: 70 },
  { label: '1:30–2 min', morning: 100, evening: 100 },
  { label: '2+ min (goal)', morning: 130, evening: 130 },
];

const CalendarScreen = () => {
  const today = useMemo(() => new Date(), []);
  const [view, setView] = useState(() => ({
    year: today.getFullYear(),
    month: today.getMonth(),
  }));

  const { days } = useBrushingMonth(view.year, view.month, today);

  const goPrev = () => {
    setView(({ year, month }) =>
      month === 0 ? { year: year - 1, month: 11 } : { year, month: month - 1 },
    );
  };
  const goNext = () => {
    setView(({ year, month }) =>
      month === 11 ? { year: year + 1, month: 0 } : { year, month: month + 1 },
    );
  };

  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <ScrollView
        className="flex-1"
        contentContainerClassName="px-5 pt-4 pb-32"
      >
        <ThemedText type="title">Calendar</ThemedText>
        <ThemedText className="mt-1 text-on-surface-muted dark:text-on-surface-muted-dark">
          Left half = morning, right half = evening.
        </ThemedText>

        <Card className="mt-6">
          <MonthView
            year={view.year}
            month={view.month}
            days={days}
            onPrev={goPrev}
            onNext={goNext}
          />
        </Card>

        <Card className="mt-4">
          <ThemedText type="subtitle">Legend</ThemedText>
          <View className="mt-3 gap-3">
            {legend.map((row) => (
              <View key={row.label} className="flex-row items-center gap-3">
                <DayCircle
                  morningSeconds={row.morning}
                  eveningSeconds={row.evening}
                  size={28}
                />
                <ThemedText>{row.label}</ThemedText>
              </View>
            ))}
          </View>
        </Card>
      </ScrollView>
    </SafeAreaView>
  );
};

export default CalendarScreen;
