#include "../CinemaOSDGeometry.h"
#include <cassert>
#include <limits>

using namespace CinemaOSDGeometry;

static void check(Rect r, int l, int t, int b, int d)
{
    assert(r.left == l && r.top == t && r.right == b && r.bottom == d);
}

int main()
{
    assert(ReadPictureRatio("[Control]\r\nstate=running\r\nratio=2.39\r\n[Video]\r\nratio=1") == 2.39);
    assert(ReadPictureRatio("[Control]\nratio=1.78\nstate=paused") == 1.78);
    assert(ReadPictureRatio("[Control]\nstate=stopped\nratio=2.39") == 0);
    assert(ReadPictureRatio("[Control]\nstate=running\nratio=\n[Video]\nratio=2.39") == 0);
    assert(ReadPictureRatio("[Control]\nstate=running\nratio=2.39bad") == 0);
    assert(ReadPictureRatio("[Control]\nstate=running\nratio=nan") == 0);
    assert(ReadPictureRatio("[Control]\nstate=running\nratio=8") == 0);
    check(FitPicture({0, 0, 3840, 2160}, 2.39), 0, 276, 3840, 1883);
    check(FitPicture({0, 0, 1920, 1080}, 2.39), 0, 138, 1920, 941);
    check(FitPicture({0, 0, 1920, 1080}, 2.35), 0, 131, 1920, 948);
    check(FitPicture({0, 0, 1920, 1080}, 1.78), 0, 0, 1920, 1080);
    check(FitPicture({0, 0, 1920, 1080}, 4.0/3), 240, 0, 1680, 1080);
    check(FitPicture({-1920, 100, 0, 1180}, 2.39), -1920, 238, 0, 1041);
    check(FitPicture({0, 138, 1920, 941}, 2.39), 0, 138, 1920, 941);
    check(FitPicture({0, 0, 1920, 1080}, 0), 0, 0, 1920, 1080);
    check(FitPicture({0, 0, 1920, 1080}, std::numeric_limits<double>::quiet_NaN()),
          0, 0, 1920, 1080);
}
