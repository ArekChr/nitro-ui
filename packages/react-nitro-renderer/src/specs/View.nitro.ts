import type { HybridObject } from 'nitro-modules'
import { Frame } from './Frame'

export interface View extends HybridObject<{ ios: 'swift' }> {
  // TODO: Special color type for more typesafety?
  backgroundColor: string
  frame: Frame

  addSubView(view: View): void
}
