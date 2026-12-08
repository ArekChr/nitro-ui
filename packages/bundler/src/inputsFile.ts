import { existsSync } from 'node:fs'
import { mkdir, writeFile } from 'node:fs/promises'
import { dirname, isAbsolute } from 'node:path'
import type { Plugin } from 'rolldown'

// Writes the source files the build read, one absolute path per line, so a build system can rerun the
// bundle when any of them changes, including files outside the app root (a shared `../src`).
export function inputsFile(file: string): Plugin {
  return {
    name: 'nitro-ui:inputs-file',
    async buildEnd(error) {
      if (error !== undefined) return
      const files = new Set<string>()
      for (const id of this.getModuleIds()) {
        // Skips virtual modules (`\0...`) and drops query suffixes such as `?raw`.
        const path = id.replace(/\?.*$/, '')
        if (isAbsolute(path) && existsSync(path)) files.add(path)
      }
      await mkdir(dirname(file), { recursive: true })
      await writeFile(file, [...files].sort().join('\n') + '\n')
    },
  }
}
