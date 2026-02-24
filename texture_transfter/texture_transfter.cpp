#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

// 計算兩個區塊的亮度誤差 (用於約束紋理形狀)
double compute_correspondence_error(const Mat& patchLBP, const Mat& targetLBP) {
    Mat diff;
    absdiff(patchLBP, targetLBP, diff);
    Scalar s = sum(diff);
    return s[0];
}

int main() {
    // 1. 載入圖片
    Mat texture = imread("../texture_img/texture2.jpg"); // 來源紋理
    Mat target = imread("../target_img/test1.jpg");   // 目標形狀 (例如一張人臉)

    if (texture.empty() || target.empty()) return -1;

    // 轉為灰階以計算亮度約束
    Mat textureGray, targetGray;
    cvtColor(texture, textureGray, COLOR_BGR2GRAY);
    cvtColor(target, targetGray, COLOR_BGR2GRAY);

    int patchSize = 5;    // 區塊大小
    int overlap = 3;       // 重疊寬度
    int stride = patchSize - overlap;

    Mat result = Mat::zeros(target.size(), CV_8UC3);

    // 2. 開始以區塊為單位進行合成
    for (int y = 0; y <= target.rows - patchSize; y += stride) {
        for (int x = 0; x <= target.cols - patchSize; x += stride) {

            Rect targetRect(x, y, patchSize, patchSize);
            Mat targetPatch = targetGray(targetRect);

            double minErr = 1e10;
            Rect bestRect;

            // 3. 在來源紋理中尋找最合適的區塊 (隨機抽樣 50 次以加速)
            for (int i = 0; i < 50; i++) {
                int sy = rand() % (texture.rows - patchSize);
                int sx = rand() % (texture.cols - patchSize);
                Rect srcRect(sx, sy, patchSize, patchSize);

                // 亮度約束誤差
                double errCorr = compute_correspondence_error(textureGray(srcRect), targetPatch);

                // (選做) 重疊區域誤差：檢查 result(targetRect) 已有部分與 texture(srcRect) 的接合度

                if (errCorr < minErr) {
                    minErr = errCorr;
                    bestRect = srcRect;
                }
            }

            // 4. 將最佳區塊貼上
            texture(bestRect).copyTo(result(targetRect));
        }
    }

    imshow("Texture Transfer Result", result);
    waitKey(0);
    return 0;
}