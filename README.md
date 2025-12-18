
Commands used:

```
brew install gstreamer pkg-config
```

Build:

```
g++ minimal_pipeline.cpp -o gst-test $(pkg-config --cflags --libs gstreamer-1.0)
```

Run:

```
./gst-test
```

For the HLS part:

```
brew install gstreamer gst-plugins-base gst-plugins-good gst-plugins-bad gst-libav
g++ hls_demos.cpp -o hls-demo $(pkg-config --cflags --libs gstreamer-1.0)
./hls-demo
```




