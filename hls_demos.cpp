#include <gst/gst.h>
#include <iostream>

// Callback: Triggered when hlsdemux switches to a different bitrate/variant
static void on_adaptive_streaming_stop(GstElement* demux, gpointer user_data) {
    g_print("HLS Event: Adaptive stream switch detected or stream stopped.\n");
}

// Callback: Triggered when a new pad is added (standard for demuxers)
static void on_pad_added(GstElement *src, GstPad *new_pad, GstElement *dest) {
    GstPad *sink_pad = gst_element_get_static_pad(dest, "sink");
    if (gst_pad_is_linked(sink_pad)) {
        g_object_unref(sink_pad);
        return;
    }
    gst_pad_link(new_pad, sink_pad);
    g_object_unref(sink_pad);
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    // 1. Create Elements
    GstElement *pipeline = gst_pipeline_new("hls-player");
    GstElement *source   = gst_element_factory_make("souphttpsrc", "source");
    GstElement *demux    = gst_element_factory_make("hlsdemux", "demuxer");
    GstElement *decode   = gst_element_factory_make("decodebin", "decoder");
    GstElement *sink     = gst_element_factory_make("autovideosink", "sink");

    if (!pipeline || !source || !demux || !decode || !sink) {
        g_printerr("Elements could not be created.\n");
        return -1;
    }

    // 2. Set HLS URL
    g_object_set(source, "location", "https://test-streams.mux.dev/x36xhzz/x36xhzz.m3u8", NULL);

    // 3. Build Pipeline
    gst_bin_add_many(GST_BIN(pipeline), source, demux, decode, sink, NULL);
    gst_element_link(source, demux);
    
    // Connect dynamic pads (hlsdemux -> decodebin -> sink)
    g_signal_connect(demux, "pad-added", G_CALLBACK(on_pad_added), decode);
    g_signal_connect(decode, "pad-added", G_CALLBACK(on_pad_added), sink);

    // 4. Handle HLS-Specific Signals
    // Most adaptive demuxers (HLS/DASH) emit signals when they change variants
    g_signal_connect(demux, "select-bitrate", G_CALLBACK(on_adaptive_streaming_stop), NULL);

    // 5. Start Playback
    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    // 6. Listen for Bus Messages (Discontinuities & Tags)
    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = NULL;
    
    bool terminate = false;
    while (!terminate) {
        msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE, 
            (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS | GST_MESSAGE_TAG | GST_MESSAGE_ELEMENT));

        if (msg != NULL) {
            switch (GST_MESSAGE_TYPE(msg)) {
                case GST_MESSAGE_TAG: {
                    GstTagList *tags;
                    gst_message_parse_tag(msg, &tags);
                    g_print("HLS Playlist Tag Updated\n");
                    gst_tag_list_unref(tags);
                    break;
                }
                case GST_MESSAGE_ERROR:
                    terminate = true;
                    break;
                case GST_MESSAGE_EOS:
                    terminate = true;
                    break;
                default:
                    break;
            }
            gst_message_unref(msg);
        }
    }

    // Cleanup
    gst_object_unref(bus);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    return 0;
}