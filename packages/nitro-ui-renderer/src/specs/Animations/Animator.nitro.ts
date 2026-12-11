import { Harmony, Android, iOS, type HybridObject } from "nitro-core";

export * from "#nitro/Animator";

@Android({
  language: 'kotlin',
  implementation: { className: 'HybridAnimator' },
})
@iOS({
    language: 'swift',
    implementation: {
        className: 'HybridAnimator'
    },
    allowInheritance: false,
})
@Harmony({ language: 'c++', implementation: { className: 'HybridAnimator', include: '<NitroUIRenderer/HybridAnimator.hpp>' } })
export declare class Animator extends HybridObject {
    startAnimation(afterDelay?: number): void;
    pauseAnimation(): void;
    stopAnimation(withoutFinishing?: boolean): void;
}