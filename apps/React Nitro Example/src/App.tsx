import {
  GestureRecognizerState,
  TapGestureRecognizer,
  Text,
  View,
  type ViewSpec,
} from "react-nitro-renderer";
import { useRef } from "react";

export function App() {
  const ref = useRef<ViewSpec>(null);

  return (
    <View
      layout={{
        flex: 1,
        justifyContent: "center",
        alignItems: "center",
      }}
    >
      <View
        ref={ref}
        layout={{
          height: 100,
          width: 100,
        }}
        style={{
          // orange in 0xRRGGBBAA
          backgroundColor: 0xffa500ff,
        }}
      />
      <Text
        gestureRecognizers={() => {
          const gesture = new TapGestureRecognizer();
          gesture.onTap = ({ state }) => {
            if (state === GestureRecognizerState.Ended) {
              const view = ref.current;
              if (!view) return;

              const animator = view.animateSpring(0.4, 0.8, () => {
                const exit = view.opacity === 1;
                view.opacity = exit ? 0 : 1;
                const scale = exit ? 0 : 1;
                view.setScale(scale, scale, scale)
              });
              animator.startAnimation();
            }
          };
          return [gesture];
        }}
      >
        Animate!
      </Text>
    </View>
  );
}
