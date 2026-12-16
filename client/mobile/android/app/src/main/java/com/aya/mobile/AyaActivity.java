package com.aya.mobile;

import android.app.Activity;
import android.os.Bundle;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.Choreographer;
import android.view.ViewGroup;

public final class AyaActivity extends Activity implements SurfaceHolder.Callback, Choreographer.FrameCallback {
    static { System.loadLibrary("AyaMobile"); }
    private SurfaceView view;
    private boolean surfaceReady;
    private boolean resumed;

    private static native boolean nativeCreateRenderer(android.view.Surface surface);
    private static native void nativeResizeRenderer(int width, int height);
    private static native void nativeRenderFrame();
    private static native void nativeDestroyRenderer();

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        view = new SurfaceView(this);
        view.getHolder().addCallback(this);
        setContentView(view, new ViewGroup.LayoutParams(-1, -1));
    }
    @Override protected void onResume() {
        super.onResume(); resumed = true;
        if (surfaceReady) Choreographer.getInstance().postFrameCallback(this);
    }
    @Override protected void onPause() {
        resumed = false; Choreographer.getInstance().removeFrameCallback(this);
        super.onPause();
    }
    @Override public void surfaceCreated(SurfaceHolder holder) {
        surfaceReady = nativeCreateRenderer(holder.getSurface());
        if (surfaceReady && resumed) Choreographer.getInstance().postFrameCallback(this);
    }
    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        nativeResizeRenderer(width, height);
    }
    @Override public void surfaceDestroyed(SurfaceHolder holder) {
        surfaceReady = false;
        Choreographer.getInstance().removeFrameCallback(this);
        nativeDestroyRenderer();
    }
    @Override public void doFrame(long frameTimeNanos) {
        if (!resumed || !surfaceReady) return;
        nativeRenderFrame();
        Choreographer.getInstance().postFrameCallback(this);
    }
}
