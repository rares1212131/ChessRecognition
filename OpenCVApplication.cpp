// OpenCVApplication.cpp : Defines the entry point for the console application.

#include "stdafx.h"
#include "common.h"
#include <opencv2/core/utils/logger.hpp>
#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <cmath>

using namespace std;
using namespace cv;

wchar_t* projectPath;

bool isInside(Mat img, int i, int j) {
    if (i >= 0 && i < img.rows && j >= 0 && j < img.cols) return true;
    else return false;
}

struct data_object {
    int area = 0;
    int r_centermass, c_centermass;
    int perimeter = 0;
    double phi = 0.0;
    double thiness = 0.0;
    double aspect_ratio = 0.0;
    int r_min = 10000000;
    int c_min = 10000000;
    int r_max = -1;
    int c_max = -1;

    vector<Point> contour;
    vector<int> horizontal_proj;
    vector<int> vertical_proj;
};

data_object calcProperties(Mat_<Vec3b> img, Vec3b color) {
    data_object d;
    d.horizontal_proj.assign(img.rows, 0);
    d.vertical_proj.assign(img.cols, 0);
    long long sum_rows = 0;
    long long sum_cols = 0;
    int di[] = { -1, 0, 1, 0 };
    int dj[] = { 0, 1, 0, -1 };

    for (int r = 0; r < img.rows; r++) {
        for (int c = 0; c < img.cols; c++) {
            if (img(r, c) == color) {
                d.area++;
                sum_rows += r;
                sum_cols += c;
                if (r < d.r_min) d.r_min = r;
                if (r > d.r_max) d.r_max = r;
                if (c < d.c_min) d.c_min = c;
                if (c > d.c_max) d.c_max = c;

                d.horizontal_proj[r]++;
                d.vertical_proj[c]++;

                bool isBorder = false;
                for (int k = 0; k < 4; k++) {
                    int nr = r + di[k];
                    int nc = c + dj[k];
                    if (!isInside(img, nr, nc) || img(nr, nc) != color) {
                        isBorder = true; break;
                    }
                }
                if (isBorder) {
                    d.perimeter++;
                    d.contour.push_back(Point(c, r));
                }
            }
        }
    }

    if (d.area == 0) return d;

    d.r_centermass = (double)sum_rows / d.area;
    d.c_centermass = (double)sum_cols / d.area;
    d.aspect_ratio = (double)(d.c_max - d.c_min + 1) / (d.r_max - d.r_min + 1);

    double sum_r1 = 0, sum_r2 = 0, sum_c2 = 0;
    for (int r = 0; r < img.rows; r++) {
        for (int c = 0; c < img.cols; c++) {
            if (img(r, c) == color) {
                sum_r1 += (r - d.r_centermass) * (c - d.c_centermass);
                sum_r2 += (r - d.r_centermass) * (r - d.r_centermass);
                sum_c2 += (c - d.c_centermass) * (c - d.c_centermass);
            }
        }
    }
    d.phi = 0.5 * atan2(2.0 * sum_r1, sum_c2 - sum_r2);

    if (d.perimeter > 0)
        d.thiness = 4.0 * CV_PI * ((double)d.area / ((double)d.perimeter * d.perimeter));

    return d;
}

void calculate_mean_stddev(Mat_<uchar> img, double& mean, double& stddev) {
    //we do this to check if the square is background or if it has piece on it
    mean = 0.0;
    int M = img.rows * img.cols;
    for (int i = 0; i < img.rows; i++) {
        for (int j = 0; j < img.cols; j++) {
            mean += img(i, j);
        }
    }
    mean /= M;  //we calculate the mean of the pixels 
    stddev = 0.0;
    for (int i = 0; i < img.rows; i++) {
        for (int j = 0; j < img.cols; j++) {
            stddev += (img(i, j) - mean) * (img(i, j) - mean);
        }
    }
    stddev = sqrt(stddev / M); //so that we can see if the standard deviation 
    //is close to 0 and an empty square has no difference to this 
}


Mat_<Vec3b> createMaskFromTemplate(string filepath) {
    Mat tpl = imread(filepath, IMREAD_UNCHANGED);  // keep the alpha channel so that you can differentiate easiliy
    //the piece from the background
    if (tpl.empty()) return Mat_<Vec3b>();

    Mat_<Vec3b> mask(tpl.rows, tpl.cols, Vec3b(255, 255, 255));
    if (tpl.channels() == 4) {
        for (int r = 0; r < tpl.rows; r++) {
            for (int c = 0; c < tpl.cols; c++) {
                Vec4b p = tpl.at<Vec4b>(r, c);
                if (p[3] > 50) { //checks if the alpha channel is different from 0, if yes, this
                    //is a piece and make it full black and the background white, like
                    //we having a blueprint of the piece
                    mask(r, c) = Vec3b(0, 0, 0);
                }
            }
        }
    }
    return mask;
}

Vec3b estimateBgColor(Mat_<Vec3b> square) {
    vector<uchar> Bs, Gs, Rs; //3 vectors for the three colours
    for (int c = 0; c < square.cols; c++) {
        Vec3b top = square(0, c);
        Vec3b bot = square(square.rows - 1, c);
        Bs.push_back(top[0]); Gs.push_back(top[1]); Rs.push_back(top[2]);
        Bs.push_back(bot[0]); Gs.push_back(bot[1]); Rs.push_back(bot[2]);
    }
    for (int r = 1; r < square.rows - 1; r++) {
        Vec3b lf = square(r, 0);
        Vec3b rt = square(r, square.cols - 1);
        Bs.push_back(lf[0]); Gs.push_back(lf[1]); Rs.push_back(lf[2]);
        Bs.push_back(rt[0]); Gs.push_back(rt[1]); Rs.push_back(rt[2]);
    }
    //we go through all 4 borders and save the colors of each pixel

    sort(Bs.begin(), Bs.end());
    sort(Gs.begin(), Gs.end());
    sort(Rs.begin(), Rs.end());
    //we sort them and then we take the middle to avoid any noise 
    return Vec3b(Bs[Bs.size() / 2], Gs[Gs.size() / 2], Rs[Rs.size() / 2]);
}

Mat_<Vec3b> createMaskFromBoardSquare(Mat_<Vec3b> square) {

    //separating the piece from the actual background
    Vec3b bg = estimateBgColor(square);
    Mat_<Vec3b> mask(square.rows, square.cols, Vec3b(255, 255, 255));
    for (int r = 0; r < square.rows; r++) {
        for (int c = 0; c < square.cols; c++) {
            Vec3b p = square(r, c);
            int diff = abs((int)p[0] - bg[0]) + abs((int)p[1] - bg[1]) + abs((int)p[2] - bg[2]);
            if (diff > 15) {
                mask(r, c) = Vec3b(0, 0, 0);
            }
        }
    }
    return mask;
}

bool isWhitePiece(Mat_<Vec3b> square, Mat_<Vec3b> mask) {
    int bright = 0, total = 0;
    for (int r = 0; r < square.rows; r++)
        for (int c = 0; c < square.cols; c++)
            if (mask(r, c) == Vec3b(0, 0, 0)) { //if in the mask the pixel is piece
                total++;
                Vec3b p = square(r, c);
                int gray = (p[0] + p[1] + p[2]) / 3;
                if (gray > 200) bright++;  //checks its bright pixels
            }
    if (total == 0) return false;
    return bright * 4 > total; //if over 25% of the pixels are bright it s white piece
}

double calculateFeatureDistance(data_object a, data_object b) {
    double area_diff = abs(a.area - b.area) / (double)(b.area + 1e-6);
    double thin_diff = abs(a.thiness - b.thiness) / (b.thiness + 1e-6);
    double aspect_diff = abs(a.aspect_ratio - b.aspect_ratio) / (b.aspect_ratio + 1e-6);
    return area_diff + thin_diff + aspect_diff;
}

void decodeBoardToFEN() {
    map<char, string> template_files = {
        {'p', "pionengru.png"},
        {'r', "turaneagra.png"},
        {'n', "calnegru.png"},
        {'b', "nebunegru.png"},
        {'q', "reginaneagra.png"},
        {'k', "regenegru.png"}
    };
    map<char, data_object> reference_features;
    Mat_<Vec3b> sample_template_mask; // mask of the first template piece, shown at the end
    for (auto const& pair : template_files) {
        Mat_<Vec3b> tpl_mask = createMaskFromTemplate("Images/" + pair.second);
        if (sample_template_mask.empty()) sample_template_mask = tpl_mask.clone(); // save only the first one
        reference_features[pair.first] = calcProperties(tpl_mask, Vec3b(0, 0, 0));
    }
    //creating the features ffor the blueprints
    char fname[MAX_PATH];
    if (!openFileDlg(fname)) {
        printf("No file selected\n");
        return;
    }

    Mat_<Vec3b> board = imread(fname, IMREAD_COLOR);

    int sq_size = board.cols / 8;
    string fen = "";
    Mat_<Vec3b> sample_square_mask; // mask of the first detected piece square, shown at the end

    for (int row = 0; row < 8; row++) {
        int empty_count = 0;

        for (int col = 0; col < 8; col++) {
            Rect roi(col * sq_size, row * sq_size, sq_size, sq_size); /// grabs the square
            Mat_<Vec3b> square = board(roi); //creates a new matrix sq size * sq size from that square


            Mat_<uchar> gray_square;
            cvtColor(square, gray_square, COLOR_BGR2GRAY);
            double mean, stddev;
            calculate_mean_stddev(gray_square, mean, stddev);  //check if it is backgroudn or not

            if (stddev < 10.0) {
                empty_count++;
                continue;
            } //checks if background, if yes skip and go next

            if (empty_count > 0) {  //if its piece, add how many empty they were
                fen += to_string(empty_count);
                empty_count = 0;
            }

            Mat_<Vec3b> mask = createMaskFromBoardSquare(square);
            if (sample_square_mask.empty()) sample_square_mask = mask.clone(); // save only the first piece mask
            data_object unknown_piece = calcProperties(mask, Vec3b(0, 0, 0)); //takes the piece from the square

            char best_match = '?';
            double min_distance = 999999.0;

            for (auto const& ref : reference_features) { //checks with the features and finds the best match
                double dist = calculateFeatureDistance(unknown_piece, ref.second);
                if (dist < min_distance) {
                    min_distance = dist;
                    best_match = ref.first;
                }
            }

            if (isWhitePiece(square, mask)) {
                best_match = toupper(best_match);
            }

            fen += best_match;
        }

        if (empty_count > 0) {
            fen += to_string(empty_count);
        }
        if (row < 7) {
            fen += "/";
        }
    }

    printf("RESULT FEN STRING:\n");
    printf("%s\n", fen.c_str());

    imshow("Chess Board", board);
    if (!sample_template_mask.empty()) imshow("Sample Template Mask", sample_template_mask);
    if (!sample_square_mask.empty())   imshow("Sample Square Mask", sample_square_mask);
    waitKey(0);
}

int main() {
    cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_FATAL);
    projectPath = _wgetcwd(0, 0);

    decodeBoardToFEN();

    return 0;
}