package com.margelo.nitro.renderer

import android.content.Context
import android.graphics.Canvas
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.widget.HorizontalScrollView
import android.widget.ScrollView
import kotlin.math.abs
import kotlin.math.roundToInt

/**
 * Scrolls its content on both axes, like `UIScrollView`. `ScrollView` only scrolls vertically, so the content goes
 * into a `HorizontalScrollView`, this view's only direct child. A drag scrolls along one axis at a time.
 */
class NitroScrollView(context: Context) : ScrollView(context), GestureHost {
  override var observeTouch: ((MotionEvent) -> Unit)? = null

  /** Called with the content offset in pixels when either axis scrolls. */
  var onContentOffsetChange: ((x: Int, y: Int) -> Unit)? = null

  private val horizontal = HorizontalScroller(context)
  private var downX = 0f
  private var downY = 0f

  init {
    horizontal.clipChildren = false
    horizontal.clipToPadding = false
    // This view draws the horizontal indicator, so it stays at the bottom of the viewport instead of the content.
    horizontal.isHorizontalScrollBarEnabled = false
    super.addView(horizontal, -1, LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.WRAP_CONTENT))
  }

  override fun addView(child: View) = horizontal.addView(child)

  override fun addView(child: View, index: Int) = horizontal.addView(child, index)

  override fun addView(child: View, params: ViewGroup.LayoutParams) = horizontal.addView(child, params)

  override fun addView(child: View, index: Int, params: ViewGroup.LayoutParams) =
    horizontal.addView(child, index, params)

  override fun removeView(view: View) {
    if (view.parent === horizontal) horizontal.removeView(view) else super.removeView(view)
  }

  override fun dispatchTouchEvent(event: MotionEvent): Boolean {
    if (!isEnabled) return false
    observeTouch?.invoke(event)
    val handled = super.dispatchTouchEvent(event)
    return handled || observeTouch != null
  }

  override fun onInterceptTouchEvent(event: MotionEvent): Boolean {
    when (event.actionMasked) {
      MotionEvent.ACTION_DOWN -> {
        downX = event.x
        downY = event.y
      }
      // ScrollView takes any drag past the touch slop vertically. Leave mostly sideways drags to the content scroller.
      MotionEvent.ACTION_MOVE ->
        if (horizontal.scrolls && abs(event.x - downX) > abs(event.y - downY)) return false
    }
    return super.onInterceptTouchEvent(event)
  }

  override fun computeHorizontalScrollRange() = horizontal.horizontalRange()

  override fun computeHorizontalScrollOffset() = horizontal.horizontalOffset()

  override fun computeHorizontalScrollExtent() = horizontal.horizontalExtent()

  override fun onScrollChanged(left: Int, top: Int, oldLeft: Int, oldTop: Int) {
    super.onScrollChanged(left, top, oldLeft, oldTop)
    reportContentOffset()
  }

  internal fun horizontalOffsetChanged() {
    awakenScrollBars()
    reportContentOffset()
  }

  // The horizontal offset lives on the content scroller, the vertical one on this view.
  private fun reportContentOffset() {
    onContentOffsetChange?.invoke(horizontal.scrollX, scrollY)
  }

  // clipChildren only clips each child to its own bounds, so clip the content at this view's edge.
  // The canvas is in scrolled content coordinates here.
  override fun dispatchDraw(canvas: Canvas) {
    if ((tag as? ViewState)?.clipsContent != true) {
      super.dispatchDraw(canvas)
      return
    }
    val save = canvas.save()
    canvas.clipRect(scrollX, scrollY, scrollX + width, scrollY + height)
    super.dispatchDraw(canvas)
    canvas.restoreToCount(save)
  }
}

private class HorizontalScroller(context: Context) : HorizontalScrollView(context) {
  /** Whether the content is wider than the viewport, or is scrolled. */
  val scrolls: Boolean
    get() = canScrollHorizontally(1) || canScrollHorizontally(-1)

  // HorizontalScrollView takes sideways drags even when the content fits, which would block vertical scrolling and
  // sideways gestures in the content.
  override fun onInterceptTouchEvent(event: MotionEvent) = scrolls && super.onInterceptTouchEvent(event)

  override fun onTouchEvent(event: MotionEvent) = scrolls && super.onTouchEvent(event)

  override fun onScrollChanged(left: Int, top: Int, oldLeft: Int, oldTop: Int) {
    super.onScrollChanged(left, top, oldLeft, oldTop)
    (parent as? NitroScrollView)?.horizontalOffsetChanged()
  }

  // This scroller lays the content out at its padding and ends its range at the content's far edge, and its padded height
  // carries the vertical offset to the outer scroll view. Without padding, a content that layout placed away from the
  // origin (a margin on it, padding on the scroll view) is moved back to the origin and the gap before it is lost. Pad by
  // the offset instead: the content keeps its frame and both ranges reach its end. Frames are absolute, so the padding is
  // left and top, not start. Padding cannot be negative, so a content placed before the origin starts at it.
  override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
    val state = getChildAt(0)?.tag as? ViewState
    if (state != null) {
      val left = (state.layoutFrame.x * state.density).roundToInt().coerceAtLeast(0)
      val top = (state.layoutFrame.y * state.density).roundToInt().coerceAtLeast(0)
      if (left != paddingLeft || top != paddingTop) setPadding(left, top, 0, 0)
    }
    super.onMeasure(widthMeasureSpec, heightMeasureSpec)
  }

  fun horizontalRange() = computeHorizontalScrollRange()

  fun horizontalOffset() = computeHorizontalScrollOffset()

  fun horizontalExtent() = computeHorizontalScrollExtent()
}
