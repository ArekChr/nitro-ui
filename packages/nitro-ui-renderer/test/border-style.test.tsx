import { expect, test } from 'bun:test'
import { created, mount } from './listHarness'

// The harness replaces the native hybrids, so the component loads after it.
const { View } = await import('../src/components/View')

function borderStyles() {
  return created.filter(view => view.kind === 'view').map(view => view.borderStyle)
}

test('a view is solid until a border style is set', () => {
  const app = mount()
  app.render(<View style={{ borderColor: 'red' }} />)
  expect(borderStyles()).toEqual(['solid'])
  app.unmount()
})

test('passes dashed and dotted border styles to the native view and resets them', () => {
  const app = mount()
  app.render(<View style={{ borderColor: 'red', borderStyle: 'dashed' }} />)
  expect(borderStyles()).toEqual(['dashed'])
  app.render(<View style={{ borderColor: 'red', borderStyle: 'dotted' }} />)
  expect(borderStyles()).toEqual(['dotted'])
  app.render(<View style={{ borderColor: 'red' }} />)
  expect(borderStyles()).toEqual(['solid'])
  app.unmount()
})
