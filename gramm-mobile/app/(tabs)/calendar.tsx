import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { ThemedView } from '@/components/themed-view';

export default function CalendarScreen() {
  return (
    <SafeAreaView className="flex-1" edges={['top']}>
      <ThemedView className="flex-1 px-5 pt-4">
        <ThemedText type="title">Calendar</ThemedText>
        <ThemedText className="mt-2 opacity-70">
          Brushing history will appear here.
        </ThemedText>
      </ThemedView>
    </SafeAreaView>
  );
}
