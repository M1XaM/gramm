import { useEffect, useState } from 'react';
import { View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { DevConsole } from '@/components/dev-console';
import { ThemedText } from '@/components/themed-text';
import { Button } from '@/components/ui/button';
import { Card } from '@/components/ui/card';
import { IconSymbol } from '@/components/ui/icon-symbol';
import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';
import { useConnection, type Status } from '@/hooks/use-connection';
import { formatRelative } from '@/lib/time';

const DOT_COLOR: Record<Status, string> = {
  disconnected: '#8E91A9',
  connecting: '#FFC311',
  connected: '#08C291',
};

const STATUS_LABEL: Record<Status, string> = {
  disconnected: 'Not connected',
  connecting: 'Connecting…',
  connected: 'Connected',
};

const batteryIcon = (pct: number | null): 'battery.100' | 'battery.25' | 'questionmark.circle' => {
  if (pct === null) return 'questionmark.circle';
  if (pct <= 20) return 'battery.25';
  return 'battery.100';
};

const ConnectionScreen = () => {
  const colorScheme = useColorScheme();
  const iconColor = Colors[colorScheme].icon;
  const mutedColor = Colors[colorScheme].muted;

  const conn = useConnection();
  const [devOpen, setDevOpen] = useState(false);

  // Force re-render every 30s so "Xm ago" stays fresh without per-second churn.
  const [, setTick] = useState(0);
  useEffect(() => {
    const id = setInterval(() => setTick((t) => t + 1), 30_000);
    return () => clearInterval(id);
  }, []);

  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <View className="flex-1 px-5 pt-4 pb-32">
        <View className="flex-row items-center justify-between">
          <ThemedText type="title">Connection</ThemedText>
          <Button label="Dev" variant="text" onPress={() => setDevOpen(true)} />
        </View>
        <ThemedText className="mt-1 text-on-surface-muted dark:text-on-surface-muted-dark">
          Your Gramm device and its latest state.
        </ThemedText>

        <Card className="mt-6">
          <View className="flex-row items-center gap-3">
            <View
              style={{ backgroundColor: DOT_COLOR[conn.status] }}
              className="w-3 h-3 rounded-full"
            />
            <ThemedText type="defaultSemiBold">{STATUS_LABEL[conn.status]}</ThemedText>
          </View>

          <View className="mt-4 flex-row items-start justify-between">
            <ThemedText style={{ color: mutedColor }}>Device</ThemedText>
            <View className="flex-1 ml-3 items-end">
              <ThemedText numberOfLines={1}>
                {conn.device?.name ?? (conn.device ? 'Unnamed device' : '—')}
              </ThemedText>
              {conn.device && (
                <ThemedText
                  style={{ color: mutedColor, fontFamily: 'monospace' }}
                  className="text-xs mt-0.5"
                  numberOfLines={1}
                >
                  {conn.device.id}
                </ThemedText>
              )}
            </View>
          </View>

          <View className="mt-4 flex-row items-center justify-between">
            <ThemedText style={{ color: mutedColor }}>Last seen</ThemedText>
            <ThemedText>
              {conn.status === 'connected'
                ? 'Now'
                : formatRelative(conn.lastConnectedAt)}
            </ThemedText>
          </View>

          <View className="mt-3 flex-row items-center justify-between">
            <ThemedText style={{ color: mutedColor }}>Battery</ThemedText>
            <View className="flex-row items-center gap-2">
              <IconSymbol
                name={batteryIcon(conn.batteryPercent)}
                size={20}
                color={iconColor}
              />
              <ThemedText>
                {conn.batteryPercent === null ? '—' : `${conn.batteryPercent}%`}
              </ThemedText>
            </View>
          </View>

          <View className="mt-5">
            {conn.status === 'connected' ? (
              <View className="gap-2">
                <Button
                  label="Save empty"
                  variant="filled"
                  block
                  onPress={() => conn.saveWeightSlot('empty')}
                />
                <Button
                  label="Save cup"
                  variant="filled"
                  block
                  onPress={() => conn.saveWeightSlot('cup')}
                />
                <Button
                  label="Save cup with toothbrush"
                  variant="filled"
                  block
                  onPress={() => conn.saveWeightSlot('full')}
                />
                <Button
                  label="Reset all weights"
                  variant="tonal"
                  block
                  onPress={conn.resetAllWeights}
                />
                <Button label="Disconnect" variant="tonal" block onPress={conn.disconnect} />
              </View>
            ) : (
              <Button
                label={conn.status === 'connecting' ? 'Connecting…' : 'Connect'}
                variant="filled"
                block
                disabled={conn.status === 'connecting'}
                onPress={conn.connect}
              />
            )}
          </View>
        </Card>
      </View>

      <DevConsole
        visible={devOpen}
        onClose={() => setDevOpen(false)}
        status={conn.status}
        messages={conn.messages}
        onClear={conn.clearMessages}
      />
    </SafeAreaView>
  );
};

export default ConnectionScreen;
