import { Harmony, Android, iOS, type HybridObject } from 'nitro-core'
import type { Size } from './Size'

export * from '#nitro/Screen'

@Android({
  language: 'kotlin',
  implementation: { className: 'HybridScreen' },
})
@iOS({
  language: 'swift',
  implementation: {
    className: 'HybridScreen',
  },
})
@Harmony({ language: 'c++', implementation: { className: 'HybridScreen', include: '<NitroUIRenderer/HybridScreen.hpp>' } })
export declare class Screen extends HybridObject {
  readonly size: Size
  readonly displayScale: number
  readonly brightness: number
}
