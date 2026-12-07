package com.margelo.nitro.links

import android.content.Intent
import com.margelo.nitroui.runtime.NitroActivity
import com.margelo.nitroui.runtime.NitroActivityInitializer

object LinksModule : NitroActivityInitializer {
  override fun onCreate(activity: NitroActivity) {
    HybridLinking.initialize(activity)
    HybridLinking.attachActivity(activity)
  }

  override fun onNewIntent(activity: NitroActivity, intent: Intent) {
    HybridLinking.onNewIntent(intent)
  }

  override fun onDestroy(activity: NitroActivity) {
    HybridLinking.detachActivity(activity)
  }
}
