import { expect, test } from 'bun:test'
import { mkdir, mkdtemp, readFile, realpath, rm, writeFile } from 'node:fs/promises'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { bundle } from '../src/bundle'

test('inputsFile lists the source files the bundle read, including ones outside the entry folder', async () => {
  const directory = await realpath(await mkdtemp(join(tmpdir(), 'nitro-bundle-inputs-')))
  try {
    // The README layout: the host folder's entry imports app code from a shared parent folder.
    const shared = join(directory, 'src/value.ts')
    const entry = join(directory, 'host/src/index.ts')
    await mkdir(join(directory, 'src'), { recursive: true })
    await mkdir(join(directory, 'host/src'), { recursive: true })
    await writeFile(shared, 'export const value = 42\n')
    await writeFile(entry, "import { value } from '../../src/value'\nconsole.log(value)\n")
    const list = join(directory, 'host/build/inputs.txt')

    await bundle(entry, undefined, { inputsFile: list, reactCompiler: false })

    const files = (await readFile(list, 'utf8')).trim().split('\n')
    expect(files).toEqual([entry, shared].sort())
  } finally {
    await rm(directory, { recursive: true, force: true })
  }
})
