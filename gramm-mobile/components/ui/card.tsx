import { Surface } from './surface';
import type { ComponentProps } from 'react';

type CardProps = ComponentProps<typeof Surface>;

export function Card({ className = '', elevated = true, ...rest }: CardProps) {
  return <Surface elevated={elevated} className={`p-4 ${className}`} {...rest} />;
}
