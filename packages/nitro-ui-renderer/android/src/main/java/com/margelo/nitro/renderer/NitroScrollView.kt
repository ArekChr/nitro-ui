package com.margelo.nitro.renderer

import android.content.Context
import android.graphics.Canvas
import android.view.MotionEvent
import android.view.View
import android.view.ViewConfiguration
import android.view.ViewGroup
import android.widget.HorizontalScrollView
import android.widget.ScrollView
import kotlin.math.abs

/**
 * Scrolls its content on both axes, like `UIScrollView`. `ScrollView` only scrolls vertically, so the content goes
 * into a `HorizontalScrollView`, this view's only direct child. A drag scrolls along one axis at a time.
 */
class NitroScrollView(context: Context) : ScrollView(context), GestureHost {
  override var observeTouch: ((MotionEvent) -> Unit)? = null

  /** Called with the content offset in pixels when either axis scrolls. */
  var onContentOffsetChange: ((x: Int, y: Int) -> Unit)? = null

  /** Set from the `keyboardDismissMode` prop. */
  var keyboardDismissMode = KeyboardDismissMode.NONE

  private val horizontal = HorizontalScroller(context)
  private var isTouching = false
  private var dismissedKeyboard = false
  private val touchSlop = ViewConfiguration.get(context).scaledTouchSlop
  private var tracksFittingDrag = false
  private var touchStartX = 0f
  private var touchStartY = 0f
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
    when (event.actionMasked) {
      MotionEvent.ACTION_DOWN -> {
        isTouching = true
        dismissedKeyboard = false
        tracksFittingDrag = !canScrollVertically(1) && !canScrollVertically(-1)
        touchStartX = event.x
        touchStartY = event.y
      }
      MotionEvent.ACTION_POINTER_DOWN -> tracksFittingDrag = false
      MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> isTouching = false
    }
    observeTouch?.invoke(event)
    val handled = super.dispatchTouchEvent(event)
    // After the children, so one that claims this move, such as a nested list, is not counted as a drag of this view.
    if (event.actionMasked == MotionEvent.ACTION_MOVE) dismissKeyboardIfDraggingFittingContent(event)
    return handled || observeTouch != null
  }

  override fun requestDisallowInterceptTouchEvent(disallowIntercept: Boolean) {
    if (disallowIntercept) tracksFittingDrag = false
    super.requestDisallowInterceptTouchEvent(disallowIntercept)
  }

  // Content that fits the viewport never scrolls, so a mostly vertical move past the touch slop is the drag.
  private fun dismissKeyboardIfDraggingFittingContent(event: MotionEvent) {
    if (!tracksFittingDrag) return
    val distanceY = abs(event.y - touchStartY)
    if (distanceY > touchSlop && distanceY > abs(event.x - touchStartX)) dismissKeyboardOnce()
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
    dismissKeyboardIfDragging()
  }

  internal fun horizontalOffsetChanged() {
    awakenScrollBars()
    reportContentOffset()
    dismissKeyboardIfDragging()
  }

  // A scroll while a finger is down is the drag. This also covers touches on content that does not handle them,
  // which skip onInterceptTouchEvent. A fling or a programmatic scroll starts without a finger down.
  private fun dismissKeyboardIfDragging() {
    if (isTouching) dismissKeyboardOnce()
  }

  private fun dismissKeyboardOnce() {
    if (dismissedKeyboard) return
    dismissedKeyboard = true
    dismissKeyboardForDrag(keyboardDismissMode)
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

  fun horizontalRange() = computeHorizontalScrollRange()

  fun horizontalOffset() = computeHorizontalScrollOffset()

  fun horizontalExtent() = computeHorizontalScrollExtent()
}
