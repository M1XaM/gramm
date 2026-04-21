import { View, type ViewProps } from 'react-native';

type SurfaceProps = ViewProps & {
  /** Raises the surface with a shadow (Material Design elevation 1). */
  elevated?: boolean;
  /** Uses the "surface container" tone — a step up from base surface. */
  container?: boolean;
};

export function Surface({
  className = '',
  elevated = false,
  container = false,
  ...rest
}: SurfaceProps) {
  const base = container
    ? 'bg-surface-container dark:bg-surface-container-dark'
    : 'bg-surface dark:bg-surface-dark';
  const shadow = elevated
    ? 'shadow-md shadow-black/20 dark:shadow-black/60'
    : '';
  return <View className={`${base} ${shadow} rounded-md3-lg ${className}`} {...rest} />;
}
