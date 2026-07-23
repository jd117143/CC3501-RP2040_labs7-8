#include <opencv2/opencv.hpp>
#include <cstdio>
#include <string>

int main()
{
    // Open the Raspberry Pi camera through GStreamer.
    std::string pipeline =
        "libcamerasrc "
        "! video/x-raw,width=800,height=600 "
        "! videoconvert "
        "! videoscale "
        "! video/x-raw,format=BGR,width=400,height=300 "
        "! videoflip method=rotate-180 "
        "! appsink drop=true max-buffers=2";

    cv::VideoCapture cap(pipeline, cv::CAP_GSTREAMER);

    if (!cap.isOpened()) {
        printf("Could not open camera.\n");
        return 1;
    }

    cv::namedWindow("Camera", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Threshold", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Controls", cv::WINDOW_AUTOSIZE);

    // Initial HSV threshold values.
    int hue_min = 0;
    int hue_max = 179;
    int saturation_min = 0;
    int saturation_max = 255;
    int value_min = 0;
    int value_max = 255;

    // Morphological operation sizes.
    int open_size = 0;
    int close_size = 0;

    cv::createTrackbar("Hue min", "Controls", &hue_min, 179);
    cv::createTrackbar("Hue max", "Controls", &hue_max, 179);

    cv::createTrackbar(
        "Saturation min", "Controls", &saturation_min, 255);
    cv::createTrackbar(
        "Saturation max", "Controls", &saturation_max, 255);

    cv::createTrackbar("Value min", "Controls", &value_min, 255);
    cv::createTrackbar("Value max", "Controls", &value_max, 255);

    cv::createTrackbar("Open size", "Controls", &open_size, 20);
    cv::createTrackbar("Close size", "Controls", &close_size, 20);

    cv::Mat frame;
    cv::Mat hsv;
    cv::Mat threshold;

    while (true) {
        if (!cap.read(frame)) {
            printf("\nCould not read a frame.\n");
            break;
        }

        // Convert the camera image from BGR to HSV.
        cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);

        // Apply the selected HSV threshold.
        cv::inRange(
            hsv,
            cv::Scalar(hue_min, saturation_min, value_min),
            cv::Scalar(hue_max, saturation_max, value_max),
            threshold);

        // Morphological opening removes small isolated noise.
        if (open_size > 0) {
            int kernel_size = 2 * open_size + 1;

            cv::Mat open_kernel = cv::getStructuringElement(
                cv::MORPH_ELLIPSE,
                cv::Size(kernel_size, kernel_size));

            cv::morphologyEx(
                threshold,
                threshold,
                cv::MORPH_OPEN,
                open_kernel);
        }

        // Morphological closing fills small holes in the detected object.
        if (close_size > 0) {
            int kernel_size = 2 * close_size + 1;

            cv::Mat close_kernel = cv::getStructuringElement(
                cv::MORPH_ELLIPSE,
                cv::Size(kernel_size, kernel_size));

            cv::morphologyEx(
                threshold,
                threshold,
                cv::MORPH_CLOSE,
                close_kernel);
        }

        // Calculate the centre of mass of the white thresholded region.
        cv::Moments moments = cv::moments(threshold, true);

        if (moments.m00 > 0.0) {
            int centre_x =
                static_cast<int>(moments.m10 / moments.m00);
            int centre_y =
                static_cast<int>(moments.m01 / moments.m00);

            printf(
                "\rDetected object centre: (%d, %d)      ",
                centre_x,
                centre_y);

            fflush(stdout);
        } else {
            printf("\rNo object detected                 ");
            fflush(stdout);
        }

        cv::imshow("Camera", frame);
        cv::imshow("Threshold", threshold);

        // Press Q or Escape to exit.
        int key = cv::waitKey(1);

        if (key == 'q' || key == 'Q' || key == 27) {
            break;
        }
    }

    printf("\n");

    cap.release();
    cv::destroyAllWindows();

    return 0;
}