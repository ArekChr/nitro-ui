import type { HybridObject, Sync } from 'nitro-modules'

export type Timeout = number

export interface Clock extends HybridObject<{ ios: 'swift' }> {
  setTimeout(ms: number, callback: () => void): Timeout
  clearTimeout(id: Timeout): void
}
