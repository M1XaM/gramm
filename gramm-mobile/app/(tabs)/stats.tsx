import { View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { Card } from '@/components/ui/card';

export default function StatsScreen() {
  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <View className="flex-1 px-5 pt-4">
        <ThemedText type="title">Stats</ThemedText>
        <ThemedText className="mt-1 opacity-70">
          Averages, streaks, and recommendations will appear here.
        </ThemedText>

        <View className="mt-6 gap-4">
          <Card>
            <ThemedText type="subtitle">Avg brushing time</ThemedText>
            <ThemedText className="mt-1 text-4xl font-bold">--</ThemedText>
          </Card>
          <Card>
            <ThemedText type="subtitle">Max streak</ThemedText>
            <ThemedText className="mt-1 text-4xl font-bold">--</ThemedText>
          </Card>
        </View>
      </View>
    </SafeAreaView>
  );
}
