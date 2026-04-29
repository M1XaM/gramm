import type { ComponentProps } from 'react';

import { Surface } from './surface';

type CardProps = ComponentProps<typeof Surface>;

export const Card = ({ className = '', elevated = true, ...rest }: CardProps) => (
  <Surface elevated={elevated} className={`p-4 ${className}`} {...rest} />
);
