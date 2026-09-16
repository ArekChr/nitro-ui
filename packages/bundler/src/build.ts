import { build } from 'rolldown'

const [entry, output] = process.argv.slice(2)

await build({
  input: entry,
  platform: 'neutral',
  output: {
    file: output,
    format: 'iife',
    name: 'NitroExample',
  },
})
