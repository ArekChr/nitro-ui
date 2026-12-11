import { Harmony, Android, iOS, type HybridObject } from 'nitro-core'
import type { Window } from './Window.nitro'

export * from '#nitro/WindowScene'

@Android({
  language: 'kotlin',
  implementation: { className: 'HybridWindowScene' },
})
@iOS({
  language: 'swift',
  implementation: {
    className: 'HybridWindowScene',
  },
  protocolConformances: [{ protocol: 'WindowScene' }],
})
@Harmony({ language: 'c++', implementation: { className: 'HybridWindowScene', include: '<NitroUIRenderer/HybridWindowScene.hpp>' } })
export declare class WindowScene extends HybridObject {
  readonly windows: Window[]
}
