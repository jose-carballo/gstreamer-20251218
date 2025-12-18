#include <gst/gst.h>
#include <iostream>

int main(int argc, char *argv[]) {
    // 1. Initialize GStreamer
    gst_init(&argc, &argv);

    // 2. Build the pipeline from a string
    // This creates a test video pattern and shows it in a window
    GstElement *pipeline = gst_parse_launch("videotestsrc ! autovideosink", NULL);

    if (!pipeline) {
        std::cerr << "Failed to create pipeline." << std::endl;
        return -1;
    }

    // 3. Start playing
    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    // 4. Wait until error or EOS (End of Stream)
    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE,
                        (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));

    // 5. Free resources
    if (msg != NULL) gst_message_unref(msg);
    gst_object_unref(bus);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);

    return 0;
}