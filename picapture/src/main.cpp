#include <opencv2/opencv.hpp>
#include <cstdio>
#include <string>
#include <vector>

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

    // Start with the full HSV range so the complete image is initially selected.
    int hue_min = 0;
    int hue_max = 179;
    int saturation_min = 0;
    int saturation_max = 255;
    int value_min = 0;
    int value_max = 255;

    // Trackbar values used to control the opening and closing kernel sizes.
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
        if (!cap.read(frame)) 
        {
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
        if (open_size > 0) 
        {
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
        if (close_size > 0) 
        {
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

        // Find the boundaries of the connected regions in the thresholded image.
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(
            threshold.clone(),
            contours,
            cv::RETR_EXTERNAL,
            cv::CHAIN_APPROX_SIMPLE);

        constexpr double MINIMUM_OBJECT_AREA = 500.0;

        bool object_detected = false;
        double largest_area = 0.0;
        cv::Point largest_centre;

        for (std::size_t index = 0; index < contours.size(); ++index)
        {
            const double area = cv::contourArea(contours[index]);

            // Ignore small regions that are likely to be thresholding noise.
            if (area < MINIMUM_OBJECT_AREA)
            {
                continue;
            }

            const cv::Moments moments = cv::moments(contours[index]);

            if (moments.m00 == 0.0)
            {
                continue;
            }

            const int centre_x =
                static_cast<int>(moments.m10 / moments.m00);
            const int centre_y =
                static_cast<int>(moments.m01 / moments.m00);

            const cv::Point centre(centre_x, centre_y);

            // Draw the detected object's boundary on the camera image.
            cv::drawContours(
                frame,
                contours,
                static_cast<int>(index),
                cv::Scalar(255, 255, 255),
                2);

            // Display the centre coordinates beside the detected object.
            const std::string coordinate_text =
                "(" + std::to_string(centre_x) +
                ", " + std::to_string(centre_y) + ")";

            cv::putText(
                frame,
                coordinate_text,
                centre + cv::Point(10, -10),
                cv::FONT_HERSHEY_SIMPLEX,
                0.5,
                cv::Scalar(255, 255, 255),
                1,
                cv::LINE_AA);

            cv::circle(
                frame,
                centre,
                4,
                cv::Scalar(255, 255, 255),
                cv::FILLED);

            object_detected = true;

            // Use the largest valid object for the terminal output.
            if (area > largest_area)
            {
                largest_area = area;
                largest_centre = centre;
            }
        }

        if (object_detected)
        {
            printf(
                "\rLargest object centre: (%d, %d)      ",
                largest_centre.x,
                largest_centre.y);
        }
        else
        {
            printf("\rNo object detected                 ");
        }

        fflush(stdout);
        cv::imshow("Camera", frame);
        cv::imshow("Threshold", threshold);

        // Press Q or Escape to exit.
        int key = cv::waitKey(1);

        if (key == 'q' || key == 'Q' || key == 27) 
        {
            break;
        }
    }

    printf("\n");

    cap.release();
    cv::destroyAllWindows();

    return 0;
}