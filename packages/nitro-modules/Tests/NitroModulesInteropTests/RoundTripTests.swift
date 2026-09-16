import NitroModulesSwiftBridge
import Testing

@Test func callsSwiftFromCxxAndUsesACxxBaseType() {
  #expect(besen.test() == 42)
}
