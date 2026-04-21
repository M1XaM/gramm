import { View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { Button } from '@/components/ui/button';
import { Card } from '@/components/ui/card';

export default function ConnectionScreen() {
  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <View className="flex-1 px-5 pt-4">
        <ThemedText type="title">Connection</ThemedText>
        <ThemedText className="mt-1 opacity-70">
          Device status, battery, and last-seen info will appear here.
        </ThemedText>

        <Card className="mt-6">
          <ThemedText type="subtitle">Device</ThemedText>
          <ThemedText className="mt-1 opacity-70">Not connected</ThemedText>
          <View className="mt-4">
            <Button label="Connect" variant="filled" />
          </View>
        </Card>
      </View>
    </SafeAreaView>
  );
}
