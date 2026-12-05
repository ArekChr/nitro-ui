import 'nitro-ui-runtime'
import { useRef } from 'react'
import { Application, renderRoot, ScrollView, Text, View, ViewController, Window, useSafeAreaInsets } from 'nitro-ui-renderer'

const framework: unknown = Reflect.get(globalThis, '__nitroUIFramework')
if (__DEV__ || typeof framework !== 'object' || framework === null || !('id' in framework) || typeof framework.id !== 'string') {
  throw new Error('Expected the compiled production Static Hermes framework')
}
const frameworkId = framework.id

function HeaderRows() {
  const insets = useSafeAreaInsets()
  const renders = useRef(0)
  renders.current += 1
  return (
    <ScrollView layout={{ flex: 1 }}>
      <View layout={{ padding: 16, gap: 8 }}>
        <Text layout={{ height: 0 }}>{`framework:${frameworkId}`}</Text>
        <Text>{`inset:${insets.top.toFixed(1)} render:${renders.current}`}</Text>
        {Array.from({ length: 64 }, (_, index) => (
          <View key={index} layout={{ height: 44, padding: 8 }}>
            <Text>{`Header collapse row ${index}`}</Text>
          </View>
        ))}
      </View>
    </ScrollView>
  )
}

Application.registerRoot((scene) => {
  const controller = new ViewController()
  renderRoot(<HeaderRows />, controller)
  return new Window(scene, controller)
})
