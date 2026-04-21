import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { ThemedView } from '@/components/themed-view';

export default function ConnectionScreen() {
  return (
    <SafeAreaView className="flex-1" edges={['top']}>
      <ThemedView className="flex-1 px-5 pt-4">
        <ThemedText type="title">Connection</ThemedText>
        <ThemedText className="mt-2 opacity-70">
          Device status, battery, and last-seen info will appear here.
        </ThemedText>
      </ThemedView>
    </SafeAreaView>
  );
}
