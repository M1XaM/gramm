import { useCallback, useEffect, useState } from 'react';
import { View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { Button } from '@/components/ui/button';
import { Card } from '@/components/ui/card';
import { IconSymbol } from '@/components/ui/icon-symbol';
import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';
import { formatRelative } from '@/lib/time';

type Status = 'disconnected' | 'connecting' | 'connected';

type Connection = {
  status: Status;
  lastConnectedAt: Date | null;
  batteryPercent: number | null;
};

const DOT_COLOR: Record<Status, string> = {
  disconnected: '#9CA3AF',
  connecting: '#FBBF24',
  connected: '#22C55E',
};

const STATUS_LABEL: Record<Status, string> = {
  disconnected: 'Not connected',
  connecting: 'Connecting…',
  connected: 'Connected',
};

function batteryIcon(pct: number | null): 'battery.100' | 'battery.25' | 'questionmark.circle' {
  if (pct === null) return 'questionmark.circle';
  if (pct <= 20) return 'battery.25';
  return 'battery.100';
}

export default function ConnectionScreen() {
  const colorScheme = useColorScheme() ?? 'light';
  const iconColor = Colors[colorScheme].icon;
  const mutedColor = Colors[colorScheme].muted;

  const [conn, setConn] = useState<Connection>({
    status: 'disconnected',
    lastConnectedAt: null,
    batteryPercent: null,
  });

  // Force re-render every 30s so "Xm ago" stays fresh without per-second churn.
  const [, setTick] = useState(0);
  useEffect(() => {
    const id = setInterval(() => setTick((t) => t + 1), 30_000);
    return () => clearInterval(id);
  }, []);

  const connect = useCallback(() => {
    setConn((c) => ({ ...c, status: 'connecting' }));
    // Simulate a 1.2s handshake. Replace with real BLE/WebSocket in task 9.
    setTimeout(() => {
      setConn({
        status: 'connected',
        lastConnectedAt: new Date(),
        batteryPercent: 74,
      });
    }, 1200);
  }, []);

  const disconnect = useCallback(() => {
    setConn((c) => ({ ...c, status: 'disconnected' }));
  }, []);

  return (
    <SafeAreaView
      className="flex-1 bg-background dark:bg-background-dark"
      edges={['top']}
    >
      <View className="flex-1 px-5 pt-4">
        <ThemedText type="title">Connection</ThemedText>
        <ThemedText className="mt-1 opacity-70">
          Your Gramm device and its latest state.
        </ThemedText>

        <Card className="mt-6">
          {/* Status row */}
          <View className="flex-row items-center gap-3">
            <View
              style={{ backgroundColor: DOT_COLOR[conn.status] }}
              className="w-3 h-3 rounded-full"
            />
            <ThemedText type="defaultSemiBold">{STATUS_LABEL[conn.status]}</ThemedText>
          </View>

          {/* Last seen */}
          <View className="mt-4 flex-row items-center justify-between">
            <ThemedText style={{ color: mutedColor }}>Last seen</ThemedText>
            <ThemedText>
              {conn.status === 'connected'
                ? 'Now'
                : formatRelative(conn.lastConnectedAt)}
            </ThemedText>
          </View>

          {/* Battery */}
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

          {/* Action */}
          <View className="mt-5">
            {conn.status === 'connected' ? (
              <Button label="Disconnect" variant="tonal" block onPress={disconnect} />
            ) : (
              <Button
                label={conn.status === 'connecting' ? 'Connecting…' : 'Connect'}
                variant="filled"
                block
                disabled={conn.status === 'connecting'}
                onPress={connect}
              />
            )}
          </View>
        </Card>
      </View>
    </SafeAreaView>
  );
}
