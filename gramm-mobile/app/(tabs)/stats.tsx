import { useMemo } from 'react';
import { ScrollView, View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { Card } from '@/components/ui/card';
import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';
import { useBrushingRange } from '@/hooks/use-brushing-history';
import { computeStats, formatDuration } from '@/lib/brushing-stats';

const StatsScreen = () => {
  const colorScheme = useColorScheme();
  const mutedColor = Colors[colorScheme].muted;

  const { start, end } = useMemo(() => {
    const today = new Date();
    const y = today.getFullYear();
    const m = today.getMonth();
    const prevY = m === 0 ? y - 1 : y;
    const prevM = m === 0 ? 11 : m - 1;
    return {
      start: new Date(prevY, prevM, 1),
      end: new Date(y, m + 1, 0),
    };
  }, []);

  const { days } = useBrushingRange(start, end);
  const stats = useMemo(() => computeStats(days), [days]);

  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <ScrollView
        className="flex-1"
        contentContainerClassName="px-5 pt-4 pb-32"
      >
        <ThemedText type="title">Stats</ThemedText>
        <ThemedText className="mt-1 text-on-surface-muted dark:text-on-surface-muted-dark">
          Based on the last 60 days of brushing.
        </ThemedText>

        <View className="mt-6 gap-4">
          <Card>
            <ThemedText style={{ color: mutedColor }}>Avg brushing time</ThemedText>
            <ThemedText className="mt-1 text-4xl font-bold">
              {formatDuration(stats.avgSeconds)}
            </ThemedText>
            <ThemedText className="mt-1 text-sm text-on-surface-muted dark:text-on-surface-muted-dark">
              Across {stats.totalSessions} session{stats.totalSessions === 1 ? '' : 's'}.
            </ThemedText>
          </Card>

          <View className="flex-row gap-4">
            <Card className="flex-1">
              <ThemedText style={{ color: mutedColor }}>Max streak</ThemedText>
              <ThemedText className="mt-1 text-4xl font-bold">
                {stats.maxBrushStreak}
              </ThemedText>
              <ThemedText className="mt-1 text-sm text-on-surface-muted dark:text-on-surface-muted-dark">
                day{stats.maxBrushStreak === 1 ? '' : 's'} in a row
              </ThemedText>
            </Card>

            <Card className="flex-1">
              <ThemedText style={{ color: mutedColor }}>Longest miss</ThemedText>
              <ThemedText className="mt-1 text-4xl font-bold">
                {stats.maxMissStreak}
              </ThemedText>
              <ThemedText className="mt-1 text-sm text-on-surface-muted dark:text-on-surface-muted-dark">
                day{stats.maxMissStreak === 1 ? '' : 's'} skipped
              </ThemedText>
            </Card>
          </View>

          <Card>
            <ThemedText type="subtitle">Recommendations</ThemedText>
            <View className="mt-3 gap-2">
              {stats.recommendations.map((r, i) => (
                <View key={i} className="flex-row gap-2">
                  <ThemedText className="text-primary dark:text-primary-dark">•</ThemedText>
                  <ThemedText className="flex-1">{r}</ThemedText>
                </View>
              ))}
            </View>
          </Card>
        </View>
      </ScrollView>
    </SafeAreaView>
  );
};

export default StatsScreen;
