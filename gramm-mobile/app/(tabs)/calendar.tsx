import { ScrollView, View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { DayCircle } from '@/components/day-circle';
import { ThemedText } from '@/components/themed-text';
import { Card } from '@/components/ui/card';

type LegendRow = { label: string; morning?: number; evening?: number };

const legend: LegendRow[] = [
  { label: 'Missed both', morning: 0, evening: 0 },
  { label: 'Morning only, short', morning: 20, evening: 0 },
  { label: 'Both ok (~1 min)', morning: 55, evening: 55 },
  { label: 'Both good (~1:30)', morning: 80, evening: 85 },
  { label: 'Both on target (≥2 min)', morning: 125, evening: 130 },
];

const samplePreviewRow = [
  { label: 1, morningSeconds: 130, eveningSeconds: 125 },
  { label: 2, morningSeconds: 100, eveningSeconds: 70 },
  { label: 3, morningSeconds: 45, eveningSeconds: 20 },
  { label: 4, morningSeconds: 0, eveningSeconds: 0 },
  { label: 5, morningSeconds: 140, eveningSeconds: 90 },
  { label: 6, morningSeconds: 85, eveningSeconds: 130 },
  { label: 7, morningSeconds: 60, eveningSeconds: 55 },
];

export default function CalendarScreen() {
  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <ScrollView
        className="flex-1"
        contentContainerClassName="px-5 pt-4 pb-8"
      >
        <ThemedText type="title">Calendar</ThemedText>
        <ThemedText className="mt-1 opacity-70">
          Each circle splits morning (left) and evening (right) brushing.
        </ThemedText>

        <Card className="mt-6">
          <ThemedText type="subtitle">Preview row</ThemedText>
          <ThemedText className="mt-1 opacity-70">
            Mock data — month grid + navigation come in task 5.
          </ThemedText>
          <View className="mt-4 flex-row flex-wrap gap-3">
            {samplePreviewRow.map((d) => (
              <DayCircle
                key={d.label}
                label={d.label}
                morningSeconds={d.morningSeconds}
                eveningSeconds={d.eveningSeconds}
                size={48}
              />
            ))}
          </View>
        </Card>

        <Card className="mt-4">
          <ThemedText type="subtitle">Legend</ThemedText>
          <View className="mt-3 gap-3">
            {legend.map((row) => (
              <View key={row.label} className="flex-row items-center gap-3">
                <DayCircle
                  morningSeconds={row.morning}
                  eveningSeconds={row.evening}
                  size={32}
                />
                <ThemedText>{row.label}</ThemedText>
              </View>
            ))}
          </View>
        </Card>
      </ScrollView>
    </SafeAreaView>
  );
}
