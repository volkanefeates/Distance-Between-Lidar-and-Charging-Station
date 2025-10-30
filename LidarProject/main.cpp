#include <iostream>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <random>
#include <numeric>
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>
#include <optional>
#include <iterator>
#include <map>
#include <SFML/Graphics.hpp>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#ifdef USE_LIBCURL
#include <curl/curl.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Point
{
    double x;
    double y;
};

struct RangeParams
{
    double range_min;
    double range_max;
    double angle_min;
    double angle_max;
    double angle_increment;
};

struct SegmentResult
{
    double x1;
    double y1;
    double x2;
    double y2;
    size_t inlier_count;
    std::vector<Point> inlier_points;
};

struct LineModel
{
    double A = 0.0;
    double B = 0.0;
    double C = 0.0;
    size_t inlier_count = 0;
};

struct IntersectionPoint
{
    double x;
    double y;
    double angle_degrees;
    double distance_to_robot;
    int segment_id_1;
    int segment_id_2;
};

double INTERSECTION_TOLERANCE = 0.0;

class SimpleTomlParser
{
private:
    std::map<std::string, std::string> values;         // Basit
    std::map<std::string, std::vector<double>> arrays; // Dizilerdegerler

public:
    // TOML dosyasini oku
    bool loadFromFile(const std::string &filename)
    {
        std::ifstream file(filename);
        if (!file.is_open())
        {
            std::cerr << "Hata: Dosya acilamadi -> " << filename << std::endl;
            return false;
        }

        std::string section = "";
        std::string line;
        std::string array_line = "";
        bool array_mode = false;

        while (std::getline(file, line))
        {
            // Bos satir veya yorum, atla
            if (line.empty() || line[0] == '#')
                continue;

            // Bosluk temizle
            size_t start = line.find_first_not_of(" \t");
            size_t end = line.find_last_not_of(" \t\r\n");
            if (start == std::string::npos)
                continue;
            line = line.substr(start, end - start + 1);

            // [Section] okuma
            if (line[0] == '[' && line[line.size() - 1] == ']')
            {
                section = line.substr(1, line.size() - 2);
                continue;
            }

            // Array basliyor mu?
            if (line.find('[') != std::string::npos)
            {
                array_mode = true;
                array_line = line;
            }

            // Array'de miyiz?
            if (array_mode)
            {
                // Array bitiyor mu?
                if (line.find(']') != std::string::npos)
                {
                    // Cok satirli array'i birlestir
                    if (array_line != line)
                        array_line += " " + line;

                    // = isaretini bul
                    size_t eq = array_line.find('=');
                    if (eq != std::string::npos)
                    {
                        // Key'i al
                        std::string key = array_line.substr(0, eq);
                        key.erase(0, key.find_first_not_of(" \t"));
                        key.erase(key.find_last_not_of(" \t") + 1);

                        // Array kismini al
                        std::string arr = array_line.substr(eq + 1);
                        size_t left = arr.find('[');
                        size_t right = arr.rfind(']');

                        if (left != std::string::npos && right != std::string::npos)
                        {
                            std::string content = arr.substr(left + 1, right - left - 1);
                            std::vector<double> numbers;

                            // Virgul ile ayir ve sayilari ekle
                            std::stringstream ss(content);
                            std::string num;
                            while (std::getline(ss, num, ','))
                            {
                                num.erase(0, num.find_first_not_of(" \t"));
                                num.erase(num.find_last_not_of(" \t") + 1);
                                if (!num.empty())
                                    numbers.push_back(std::stod(num));
                            }

                            // Section varsa ekle
                            std::string full_key = section.empty() ? key : (section + "." + key);
                            arrays[full_key] = numbers;
                        }
                    }

                    array_mode = false;
                    array_line = "";
                }
                else if (array_line != line)
                {
                    // Array devam ediyor
                    array_line += " " + line;
                }
                continue;
            }

            // Normal key = value okuma
            size_t eq = line.find('=');
            if (eq != std::string::npos)
            {
                std::string key = line.substr(0, eq);
                std::string value = line.substr(eq + 1);

                // Bosluklari temizle
                key.erase(0, key.find_first_not_of(" \t"));
                key.erase(key.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t"));
                value.erase(value.find_last_not_of(" \t\r\n") + 1);

                // Tirnak varsa kaldir
                if (value.size() >= 2 && value[0] == '"' && value[value.size() - 1] == '"')
                    value = value.substr(1, value.size() - 2);

                // Section varsa ekle
                std::string full_key = section.empty() ? key : (section + "." + key);
                values[full_key] = value;
            }
        }

        file.close();
        return true;
    }

    // Deger alma fonksiyonlari
    std::string getString(const std::string &key)
    {
        if (values.find(key) != values.end())
            return values[key];
        return "";
    }

    // Return double value for key. If missing or invalid, return default_value.
    double getDouble(const std::string &key, double default_value = 0.0)
    {
        auto it = values.find(key);
        if (it == values.end())
            return default_value;
        try
        {
            return std::stod(it->second);
        }
        catch (...)
        {
            return default_value;
        }
    }

    std::vector<double> getArray(const std::string &key)
    {
        if (arrays.find(key) != arrays.end())
            return arrays[key];
        return std::vector<double>();
    }
};

// --- KOORDİNAT DÖNÜŞÜMÜ  ---
std::vector<Point> ConvertToPoints(
    const std::vector<double> &raw_ranges,
    const RangeParams &params)
{
    std::vector<Point> points;

    auto is_invalid_range = [&](double val)
    {
        return val < params.range_min || val > params.range_max || std::abs(val) >= 999.0 || val <= 0.0;
    };
    double current_angle = params.angle_min;
    for (size_t i = 0; i < raw_ranges.size(); ++i)
    {
        const double range_i = raw_ranges[i];
        double ang = current_angle;

        if (ang < params.angle_min - 1e-9 || ang > params.angle_max + 1e-9)
        {
            current_angle += params.angle_increment;
            continue;
        }

        if (is_invalid_range(range_i))
        {
            current_angle += params.angle_increment;
            continue;
        }

        double x = range_i * std::cos(ang);
        double y = range_i * std::sin(ang);
        points.push_back({x, y});

        current_angle += params.angle_increment;
    }
    return points;
}

// --- RANSAC GÖVDESİ  ---
class RANSAC_Core
{
public:
    RANSAC_Core() { random_generator.seed(std::random_device{}()); }

    std::pair<LineModel, std::vector<int>> find_best_model(
        const std::vector<Point> &points,
        size_t min_inliers_count,
        double distance_threshold,
        int max_iterations);

    LineModel refit_model_public(const std::vector<Point> &inlier_points)
    {
        return refit_model(inlier_points);
    }

private:
    std::mt19937 random_generator;

    std::vector<int> random_sample(size_t max_index)
    {
        std::vector<int> indices(max_index);
        std::iota(indices.begin(), indices.end(), 0);
        std::shuffle(indices.begin(), indices.end(), random_generator);
        return {indices[0], indices[1]};
    }

    LineModel compute_model(const Point &p1, const Point &p2)
    {
        LineModel model;
        if (std::abs(p1.x - p2.x) < 1e-6 && std::abs(p1.y - p2.y) < 1e-6)
            return model;
        model.A = p2.y - p1.y;
        model.B = p1.x - p2.x;
        model.C = -(model.A * p1.x + model.B * p1.y);
        return model;
    }

    double distance_to_line(const Point &p, const LineModel &line)
    {
        if (std::abs(line.A) < 1e-6 && std::abs(line.B) < 1e-6)
        {
            return std::numeric_limits<double>::max();
        }
        double numerator = std::abs(line.A * p.x + line.B * p.y + line.C);
        double denominator = std::sqrt(line.A * line.A + line.B * line.B);
        return numerator / denominator;
    }

    LineModel refit_model(const std::vector<Point> &inlier_points)
    {
        // Use PCA / total least squares (orthogonal least squares) to fit a line
        size_t n = inlier_points.size();
        if (n < 2)
            return {};

        // compute centroid
        double cx = 0.0, cy = 0.0;
        for (const auto &p : inlier_points)
        {
            cx += p.x;
            cy += p.y;
        }
        cx /= double(n);
        cy /= double(n);

        // compute covariance matrix elements
        double Sxx = 0.0, Sxy = 0.0, Syy = 0.0;
        for (const auto &p : inlier_points)
        {
            double rx = p.x - cx;
            double ry = p.y - cy;
            Sxx += rx * rx;
            Sxy += rx * ry;
            Syy += ry * ry;
        }
        Sxx /= double(n);
        Sxy /= double(n);
        Syy /= double(n);

        // principal component: compute angle of eigenvector analytically
        double theta = 0.5 * std::atan2(2.0 * Sxy, (Sxx - Syy));
        double vx = std::cos(theta);
        double vy = std::sin(theta);

        // Line normal (A,B) is perpendicular to direction (vx,vy)
        LineModel fitted_model;
        fitted_model.A = -vy; // normal x
        fitted_model.B = vx;  // normal y
        fitted_model.C = -(fitted_model.A * cx + fitted_model.B * cy);
        return fitted_model;
    }
};

std::pair<LineModel, std::vector<int>> RANSAC_Core::find_best_model(
    const std::vector<Point> &points,
    size_t min_inliers_count,
    double distance_threshold,
    int max_iterations)
{
    if (points.size() < 2)
        return {LineModel{}, {}};

    LineModel best_model;
    std::vector<int> best_inliers;
    size_t max_inliers = 0;

    for (int i = 0; i < max_iterations; ++i)
    {
        if (points.size() < 2)
            break;
        std::vector<int> sample_indices = random_sample(points.size());
        const Point &p1 = points[sample_indices[0]];
        const Point &p2 = points[sample_indices[1]];

        LineModel current_model = compute_model(p1, p2);
        if (current_model.A == 0.0 && current_model.B == 0.0)
            continue;

        std::vector<int> current_inliers_indices;
        for (size_t j = 0; j < points.size(); ++j)
        {
            if (distance_to_line(points[j], current_model) < distance_threshold)
            {
                current_inliers_indices.push_back(j);
            }
        }

        if (current_inliers_indices.size() >= min_inliers_count && current_inliers_indices.size() > max_inliers)
        {
            std::vector<Point> inlier_points_for_refit;
            for (int idx : current_inliers_indices)
            {
                inlier_points_for_refit.push_back(points[idx]);
            }
            LineModel refitted_model = refit_model(inlier_points_for_refit);

            std::vector<int> final_inliers_indices;
            for (size_t j = 0; j < points.size(); ++j)
            {
                if (distance_to_line(points[j], refitted_model) < distance_threshold)
                {
                    final_inliers_indices.push_back(j);
                }
            }

            if (final_inliers_indices.size() > max_inliers)
            {
                max_inliers = final_inliers_indices.size();
                best_model = refitted_model;
                best_model.inlier_count = max_inliers;
                best_inliers = std::move(final_inliers_indices);
            }
        }
    }

    return {best_model, best_inliers};
}

std::vector<SegmentResult> detectLines(
    const std::vector<Point> &data,
    size_t min_inliers_count,
    double distance_threshold,
    int max_iterations,
    double max_point_gap)
{
    std::cerr << "DEBUG detectLines: data=" << data.size()
              << " min_inliers=" << min_inliers_count
              << " threshold=" << distance_threshold
              << " max_point_gap=" << max_point_gap << "\n";
    std::vector<SegmentResult> segment_list;
    std::vector<Point> remaining_data = data;
    std::vector<int> remaining_original_indices(data.size());
    std::iota(remaining_original_indices.begin(), remaining_original_indices.end(), 0);
    RANSAC_Core ransac;

    while (remaining_data.size() >= min_inliers_count)
    {
        auto [model, local_inlier_indices] = ransac.find_best_model(
            remaining_data,
            min_inliers_count,
            distance_threshold,
            max_iterations);

        if (model.inlier_count < min_inliers_count)
        {
            break;
        }

        std::vector<std::pair<int, Point>> indexed_inliers;
        for (int local_idx : local_inlier_indices)
        {
            int original_idx = remaining_original_indices[local_idx];
            indexed_inliers.push_back({original_idx, remaining_data[local_idx]});
        }
        std::sort(indexed_inliers.begin(), indexed_inliers.end(),
                  [](const auto &a, const auto &b)
                  { return a.first < b.first; });

        std::vector<int> segmented_local_indices_to_remove;

        size_t segment_start_idx = 0;
        for (size_t k = 1; k < indexed_inliers.size(); ++k)
        {
            bool is_consecutive = (indexed_inliers[k].first - indexed_inliers[k - 1].first == 1);
            const Point &p_prev = indexed_inliers[k - 1].second;
            const Point &p_curr = indexed_inliers[k].second;
            double dist = std::sqrt(pow(p_curr.x - p_prev.x, 2) + pow(p_curr.y - p_prev.y, 2));

            bool should_break = !is_consecutive || (is_consecutive && dist > max_point_gap);

            if (should_break)
            {
                size_t segment_length = k - segment_start_idx;
                if (segment_length >= min_inliers_count)
                {
                    std::vector<Point> segment_points;
                    segment_points.reserve(segment_length);
                    for (size_t i = segment_start_idx; i < k; ++i)
                    {
                        segment_points.push_back(indexed_inliers[i].second);
                        auto it = std::find(remaining_original_indices.begin(), remaining_original_indices.end(), indexed_inliers[i].first);
                        if (it != remaining_original_indices.end())
                        {
                            segmented_local_indices_to_remove.push_back(std::distance(remaining_original_indices.begin(), it));
                        }
                    }

                    LineModel seg_model = ransac.refit_model_public(segment_points);

                    double dir_x = -seg_model.B;
                    double dir_y = seg_model.A;
                    double dnorm = std::sqrt(dir_x * dir_x + dir_y * dir_y);
                    if (dnorm < 1e-9)
                    {
                        dir_x = 1.0;
                        dir_y = 0.0;
                        dnorm = 1.0;
                    }
                    dir_x /= dnorm;
                    dir_y /= dnorm;

                    double cx = 0.0, cy = 0.0;
                    for (const auto &pp : segment_points)
                    {
                        cx += pp.x;
                        cy += pp.y;
                    }
                    cx /= double(segment_points.size());
                    cy /= double(segment_points.size());

                    double min_t = std::numeric_limits<double>::infinity();
                    double max_t = -std::numeric_limits<double>::infinity();
                    for (const auto &pp : segment_points)
                    {
                        double t = dir_x * (pp.x - cx) + dir_y * (pp.y - cy);
                        if (t < min_t)
                            min_t = t;
                        if (t > max_t)
                            max_t = t;
                    }

                    Point p1{cx + min_t * dir_x, cy + min_t * dir_y};
                    Point p2{cx + max_t * dir_x, cy + max_t * dir_y};

                    SegmentResult new_segment;
                    new_segment.x1 = p1.x;
                    new_segment.y1 = p1.y;
                    new_segment.x2 = p2.x;
                    new_segment.y2 = p2.y;
                    new_segment.inlier_count = segment_length;
                    new_segment.inlier_points = segment_points;

                    segment_list.push_back(new_segment);
                }
                segment_start_idx = k;
            }
        }

        size_t last_segment_length = indexed_inliers.size() - segment_start_idx;
        if (last_segment_length >= min_inliers_count)
        {
            std::vector<Point> segment_points;
            segment_points.reserve(last_segment_length);
            for (size_t i = segment_start_idx; i < indexed_inliers.size(); ++i)
            {
                segment_points.push_back(indexed_inliers[i].second);
                auto it = std::find(remaining_original_indices.begin(), remaining_original_indices.end(), indexed_inliers[i].first);
                if (it != remaining_original_indices.end())
                {
                    segmented_local_indices_to_remove.push_back(std::distance(remaining_original_indices.begin(), it));
                }
            }

            LineModel seg_model = ransac.refit_model_public(segment_points);
            double dir_x = -seg_model.B;
            double dir_y = seg_model.A;
            double dnorm = std::sqrt(dir_x * dir_x + dir_y * dir_y);
            if (dnorm < 1e-9)
            {
                dir_x = 1.0;
                dir_y = 0.0;
                dnorm = 1.0;
            }
            dir_x /= dnorm;
            dir_y /= dnorm;

            double cx = 0.0, cy = 0.0;
            for (const auto &pp : segment_points)
            {
                cx += pp.x;
                cy += pp.y;
            }
            cx /= double(segment_points.size());
            cy /= double(segment_points.size());

            double min_t = std::numeric_limits<double>::infinity();
            double max_t = -std::numeric_limits<double>::infinity();
            for (const auto &pp : segment_points)
            {
                double t = dir_x * (pp.x - cx) + dir_y * (pp.y - cy);
                if (t < min_t)
                    min_t = t;
                if (t > max_t)
                    max_t = t;
            }

            Point p1{cx + min_t * dir_x, cy + min_t * dir_y};
            Point p2{cx + max_t * dir_x, cy + max_t * dir_y};

            SegmentResult new_segment;
            new_segment.x1 = p1.x;
            new_segment.y1 = p1.y;
            new_segment.x2 = p2.x;
            new_segment.y2 = p2.y;
            new_segment.inlier_count = last_segment_length;
            new_segment.inlier_points = segment_points;

            segment_list.push_back(new_segment);
        }

        if (segmented_local_indices_to_remove.empty())
        {
            std::sort(local_inlier_indices.rbegin(), local_inlier_indices.rend());
            for (int idx : local_inlier_indices)
            {
                if (idx < remaining_data.size())
                {
                    remaining_data.erase(remaining_data.begin() + idx);
                    remaining_original_indices.erase(remaining_original_indices.begin() + idx);
                }
            }
        }
        else
        {
            std::sort(segmented_local_indices_to_remove.rbegin(), segmented_local_indices_to_remove.rend());
            for (int local_idx : segmented_local_indices_to_remove)
            {
                if (local_idx < remaining_data.size())
                {
                    remaining_data.erase(remaining_data.begin() + local_idx);
                    remaining_original_indices.erase(remaining_original_indices.begin() + local_idx);
                }
            }
        }
    }
    return segment_list;
}

std::optional<Point> computeIntersection(const SegmentResult &seg1, const SegmentResult &seg2)
{
    auto clamp = [](double v, double a, double b)
    {
        return std::max(a, std::min(b, v));
    };

    auto point_add = [](const Point &a, const Point &b)
    { return Point{a.x + b.x, a.y + b.y}; };
    auto point_sub = [](const Point &a, const Point &b)
    { return Point{a.x - b.x, a.y - b.y}; };
    auto point_mul = [](const Point &a, double s)
    { return Point{a.x * s, a.y * s}; };
    auto dot = [](const Point &a, const Point &b)
    { return a.x * b.x + a.y * b.y; };
    auto norm2 = [&](const Point &p)
    { return dot(p, p); };

    Point A{seg1.x1, seg1.y1}, B{seg1.x2, seg1.y2};
    Point C{seg2.x1, seg2.y1}, D{seg2.x2, seg2.y2};

    Point u = point_sub(B, A);
    Point v = point_sub(D, C);

    double denom = u.x * v.y - u.y * v.x;
    const double EPS = 1e-12;

    if (std::abs(denom) > EPS)
    {
        double t = ((C.x - A.x) * v.y - (C.y - A.y) * v.x) / denom;
        double s = ((C.x - A.x) * u.y - (C.y - A.y) * u.x) / denom;

        if (t >= 0.0 && t <= 1.0 && s >= 0.0 && s <= 1.0)
        {
            Point P = point_add(A, point_mul(u, t));
            return std::optional<Point>(P);
        }
    }

    Point w = point_sub(A, C);
    double a = dot(u, u);
    double b = dot(u, v);
    double c = dot(v, v);
    double d = dot(u, w);
    double e = dot(v, w);
    double denom2 = a * c - b * b;
    double sc, sN, sD = denom2;
    double tc, tN, tD = denom2;

    const double EPS2 = 1e-12;
    if (denom2 < EPS2)
    {
        sN = 0.0;
        sD = 1.0;
        tN = e;
        tD = c;
    }
    else
    {
        sN = (b * e - c * d);
        tN = (a * e - b * d);

        if (sN < 0.0)
        {
            sN = 0.0;
            tN = e;
            tD = c;
        }
        else if (sN > sD)
        {
            sN = sD;
            tN = e + b;
            tD = c;
        }
    }

    if (tN < 0.0)
    {
        tN = 0.0;
        if (-d < 0.0)
        {
            sN = 0.0;
        }
        else if (-d > a)
        {
            sN = sD;
        }
        else
        {
            sN = -d;
            sD = a;
        }
    }
    else if (tN > tD)
    {
        tN = tD;
        if ((-d + b) < 0.0)
        {
            sN = 0.0;
        }
        else if ((-d + b) > a)
        {
            sN = sD;
        }
        else
        {
            sN = (-d + b);
            sD = a;
        }
    }

    sc = (std::abs(sN) < 1e-12) ? 0.0 : sN / sD;
    tc = (std::abs(tN) < 1e-12) ? 0.0 : tN / tD;

    Point closestOnAB = point_add(A, point_mul(u, sc));
    Point closestOnCD = point_add(C, point_mul(v, tc));

    double dx = closestOnAB.x - closestOnCD.x;
    double dy = closestOnAB.y - closestOnCD.y;
    double closest_dist = std::sqrt(dx * dx + dy * dy);

    if (closest_dist <= INTERSECTION_TOLERANCE)
    {
        return std::optional<Point>(Point{(closestOnAB.x + closestOnCD.x) * 0.5, (closestOnAB.y + closestOnCD.y) * 0.5});
    }

    return std::nullopt;
}

double computeAngleBetweenLines(const SegmentResult &seg1, const SegmentResult &seg2)
{
    double dx1 = seg1.x2 - seg1.x1;
    double dy1 = seg1.y2 - seg1.y1;
    double len1 = std::sqrt(dx1 * dx1 + dy1 * dy1);

    double dx2 = seg2.x2 - seg2.x1;
    double dy2 = seg2.y2 - seg2.y1;
    double len2 = std::sqrt(dx2 * dx2 + dy2 * dy2);

    if (len1 < 1e-9 || len2 < 1e-9)
        return 0.0;

    dx1 /= len1;
    dy1 /= len1;
    dx2 /= len2;
    dy2 /= len2;

    double dot = dx1 * dx2 + dy1 * dy2;

    dot = std::max(-1.0, std::min(1.0, dot));

    double angle_rad = std::acos(std::abs(dot));

    double angle_deg = angle_rad * 180.0 / M_PI;
    if (angle_deg < 60.0)
    {
        angle_deg = 180.0 - angle_deg;
    }
    return angle_deg;
}

// Burada robotun şarj istasyonu ile olan mesafesini hesaplıyoruz
double distanceToRobot(const Point &p, double robot_x = 0.0, double robot_y = 0.0)
{
    double dx = p.x - robot_x;
    double dy = p.y - robot_y;
    return std::sqrt(dx * dx + dy * dy);
}

std::vector<IntersectionPoint> findValidIntersections(
    const std::vector<SegmentResult> &segments,
    double min_intersection_angle = 60.0,
    double robot_x = 0.0,
    double robot_y = 0.0)
{
    std::vector<IntersectionPoint> valid_intersections;

    for (size_t i = 0; i < segments.size(); ++i)
    {
        for (size_t j = i + 1; j < segments.size(); ++j)
        {
            auto intersection = computeIntersection(segments[i], segments[j]);

            if (!intersection.has_value())
                continue;

            double angle_between_lines = computeAngleBetweenLines(segments[i], segments[j]);

            if (angle_between_lines > min_intersection_angle)
            {
                Point p = intersection.value();
                double dist = distanceToRobot(p, robot_x, robot_y);

                double bearing_rad = std::atan2(p.y - robot_y, p.x - robot_x);
                double bearing_deg = bearing_rad * 180.0 / M_PI;
                if (bearing_deg < 0.0)
                    bearing_deg += 360.0;

                IntersectionPoint ip;
                ip.x = p.x;
                ip.y = p.y;
                ip.angle_degrees = angle_between_lines;
                ip.distance_to_robot = dist;
                ip.segment_id_1 = i + 1;
                ip.segment_id_2 = j + 1;

                valid_intersections.push_back(ip);
            }
        }
    }
    return valid_intersections;
}

// --- GÖRSELLEŞTİRME BÖLÜMÜ ---
// Değişiklik 1: Bilgi paneli (legend) için ekstra genişlik tanımla
constexpr int WINDOW_SIZE = 800;
constexpr int LEGEND_WIDTH = 300; // Bilgi paneli için 300 piksel genişlik
constexpr float WORLD_SIZE_METERS = 6.0f;
constexpr float SCALE_FACTOR = 130.0f;
constexpr float ROBOT_X = 0.0f;
constexpr float ROBOT_Y = 0.0f;

sf::Vector2f toScreenCoord(double world_x, double world_y)
{
    // Bu fonksiyon değişmedi, hala 800x800'lük ana alanı kullanıyor
    float screen_x = (float)world_x * SCALE_FACTOR + WINDOW_SIZE / 2.0f;
    float screen_y = WINDOW_SIZE / 2.0f - (float)world_y * SCALE_FACTOR;
    return sf::Vector2f(screen_x, screen_y);
}

// BİLGİ PANELİ (LEGEND) İÇİN YARDIMCI ÇİZİM FONKSİYONU
// BİLGİ PANELİ (LEGEND) İÇİN YARDIMCI ÇİZİM FONKSİYONU
// SFML 2.6 API: setPosition(sf::Vector2f) kullanır
void drawLegendEntry(sf::RenderWindow &window, sf::Font &font,
                     float x, float y,
                     sf::Shape &icon,
                     const std::string &textLine1,
                     const std::string &textLine2 = "")
{
    // Simgeyi çiz
    icon.setPosition(sf::Vector2f(x, y + 5.0f));
    window.draw(icon);

    // Metni ayarla ve çiz
    sf::Text legendText(font);
    legendText.setCharacterSize(12);
    legendText.setFillColor(sf::Color::Black);
    float text_x = x + 25.0f;

    if (!textLine2.empty())
    {
        // İki satırlı metin
        legendText.setString(textLine1);
        legendText.setPosition(sf::Vector2f(text_x, y));
        window.draw(legendText);

        legendText.setString(textLine2);
        legendText.setPosition(sf::Vector2f(text_x, y + 14.0f));
        window.draw(legendText);
    }
    else
    {
        // Tek satırlı metin (dikeyde ortala)
        legendText.setString(textLine1);
        legendText.setPosition(sf::Vector2f(text_x, y + 3.0f));
        window.draw(legendText);
    }
}

// GÜNCELLENMİŞ VE SFML 2.6.x (EN SON SÜRÜM) İLE TAM UYUMLU GÖRSELLEŞTİRME FONKSİYONU
void visualize_lidar_data(
    const std::vector<Point> &all_raw_points,
    const std::vector<SegmentResult> &segments,
    const std::vector<IntersectionPoint> &intersections)
{
    sf::Font font;
    if (!font.openFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cerr << "Hata: Font dosyasi yuklenemedi! Etiketler olmayacak." << std::endl;
    }

    // SFML 2.6 API: VideoMode(sf::Vector2u)
    sf::RenderWindow window(
        sf::VideoMode(sf::Vector2u(WINDOW_SIZE + LEGEND_WIDTH, WINDOW_SIZE)),
        "Lidar Segment Tespiti - SFML (6x6m Harita + Bilgi Paneli)");
    window.setFramerateLimit(60);

    // SFML 2.6 API: std::optional<sf::Event> kullanan olay döngüsü
    while (window.isOpen())
    {
        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
        }

        window.clear(sf::Color::White);

        // --- Ana Plot Alanı (Grid ve Çerçeve) ---
        for (float i = -WORLD_SIZE_METERS / 2.0f; i <= WORLD_SIZE_METERS / 2.0f; i += 1.0f)
        {
            sf::Color gridColor(220, 220, 220);

            sf::Vertex vertical_line[2];
            vertical_line[0].position = toScreenCoord(i, -WORLD_SIZE_METERS / 2.0f);
            vertical_line[0].color = gridColor;
            vertical_line[1].position = toScreenCoord(i, WORLD_SIZE_METERS / 2.0f);
            vertical_line[1].color = gridColor;
            window.draw(vertical_line, 2, sf::PrimitiveType::Lines);

            sf::Vertex horizontal_line[2];
            horizontal_line[0].position = toScreenCoord(-WORLD_SIZE_METERS / 2.0f, i);
            horizontal_line[0].color = gridColor;
            horizontal_line[1].position = toScreenCoord(WORLD_SIZE_METERS / 2.0f, i);
            horizontal_line[1].color = gridColor;
            window.draw(horizontal_line, 2, sf::PrimitiveType::Lines);
        }

        sf::RectangleShape frame;
        frame.setSize(sf::Vector2f(WINDOW_SIZE, WINDOW_SIZE));
        frame.setPosition(sf::Vector2f(0.0f, 0.0f));
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(sf::Color::Black);
        frame.setOutlineThickness(2.0f);
        window.draw(frame);

        sf::RectangleShape legendBackground(sf::Vector2f(LEGEND_WIDTH, WINDOW_SIZE));
        legendBackground.setPosition(sf::Vector2f(WINDOW_SIZE, 0.0f));
        legendBackground.setFillColor(sf::Color::White);
        legendBackground.setOutlineColor(sf::Color(220, 220, 220));
        legendBackground.setOutlineThickness(1.0f);
        window.draw(legendBackground);

        // --- Plot Öğeleri (Noktalar, Segmentler, Kesişimler) ---
        for (const auto &p : all_raw_points)
        {
            sf::CircleShape point(4.0f);
            point.setFillColor(sf::Color(190, 220, 255, 150));
            point.setOrigin(sf::Vector2f(3.0f, 3.0f));
            point.setPosition(toScreenCoord(p.x, p.y));
            window.draw(point);
        }

        int segment_id = 1;
        const float LINE_THICKNESS = 3.5f;

        for (const auto &seg : segments)
        {
            sf::Vector2f screen_start = toScreenCoord(seg.x1, seg.y1);
            sf::Vector2f screen_end = toScreenCoord(seg.x2, seg.y2);

            float dx = screen_end.x - screen_start.x;
            float dy = screen_end.y - screen_start.y;
            float length = std::sqrt(dx * dx + dy * dy);
            float angle_deg = std::atan2(dy, dx) * 180.0f / M_PI;

            for (const auto &p_inlier : seg.inlier_points)
            {
                sf::CircleShape inlier_point(4.0f);
                inlier_point.setFillColor(sf::Color::Green);
                inlier_point.setOrigin(sf::Vector2f(3.0f, 3.0f));
                inlier_point.setPosition(toScreenCoord(p_inlier.x, p_inlier.y));
                window.draw(inlier_point);
            }

            sf::RectangleShape line_rect;
            line_rect.setSize(sf::Vector2f(length, LINE_THICKNESS));
            line_rect.setFillColor(sf::Color(34, 139, 34));
            line_rect.setOrigin(sf::Vector2f(0.0f, LINE_THICKNESS / 2.0f));
            line_rect.setPosition(screen_start);
            // DÜZELTME: sf::degrees() eklendi
            line_rect.setRotation(sf::degrees(angle_deg));
            window.draw(line_rect);

            if (!font.getInfo().family.empty())
            {
                sf::Text label(font);
                label.setString("d" + std::to_string(segment_id));
                label.setCharacterSize(14);
                label.setFillColor(sf::Color::Black);
                sf::Vector2f screen_center((screen_start.x + screen_end.x) / 2.0f, (screen_start.y + screen_end.y) / 2.0f);

                sf::FloatRect text_bounds = label.getLocalBounds();
                // DÜZELTME: .size.x ve .size.y kullanıldı
                label.setOrigin(sf::Vector2f(text_bounds.size.x / 2.0f, text_bounds.size.y / 2.0f));
                label.setPosition(screen_center);
                window.draw(label);
            }

            segment_id++;
        }

        int intersection_id_counter = 1;
        for (const auto &intersection : intersections)
        {
            sf::Vector2f intersection_pos = toScreenCoord(intersection.x, intersection.y);
            sf::Vector2f robot_pos = toScreenCoord(ROBOT_X, ROBOT_Y);

            sf::CircleShape intersectionCircle(6.0f);
            intersectionCircle.setFillColor(sf::Color(255, 165, 0));
            intersectionCircle.setOutlineColor(sf::Color::Black);
            intersectionCircle.setOutlineThickness(1.5f);
            intersectionCircle.setOrigin(sf::Vector2f(6.0f, 6.0f));
            intersectionCircle.setPosition(intersection_pos);
            window.draw(intersectionCircle);

            float dx = intersection_pos.x - robot_pos.x;
            float dy = intersection_pos.y - robot_pos.y;
            float total_length = std::sqrt(dx * dx + dy * dy);

            const float dash_length = 10.0f;
            const float gap_length = 5.0f;
            const float dash_thickness = 2.5f;

            float current_length = 0.0f;
            bool is_dash = true;

            while (current_length < total_length)
            {
                float segment_length = is_dash ? dash_length : gap_length;
                if (current_length + segment_length > total_length)
                    segment_length = total_length - current_length;

                if (is_dash)
                {
                    float t1 = current_length / total_length;
                    float t2 = (current_length + segment_length) / total_length;

                    sf::Vector2f start(robot_pos.x + t1 * dx, robot_pos.y + t1 * dy);
                    sf::Vector2f end(robot_pos.x + t2 * dx, robot_pos.y + t2 * dy);

                    float seg_dx = end.x - start.x;
                    float seg_dy = end.y - start.y;
                    float seg_len = std::sqrt(seg_dx * seg_dx + seg_dy * seg_dy);
                    float seg_angle = std::atan2(seg_dy, seg_dx) * 180.0f / M_PI;

                    sf::RectangleShape dash;
                    dash.setSize(sf::Vector2f(seg_len, dash_thickness));
                    dash.setFillColor(sf::Color::Red);
                    dash.setOrigin(sf::Vector2f(0.0f, dash_thickness / 2.0f));
                    dash.setPosition(start);
                    // DÜZELTME: sf::degrees() eklendi
                    dash.setRotation(sf::degrees(seg_angle));
                    window.draw(dash);
                }
                current_length += segment_length;
                is_dash = !is_dash;
            }

            if (!font.getInfo().family.empty())
            {
                // Kesişim Etiketi (B1 (d1nd2) formatında)
                sf::Text intersection_label(font);
                std::ostringstream oss;
                oss << "B" << intersection_id_counter << " (d" << intersection.segment_id_1 << "nd" << intersection.segment_id_2 << ")";
                intersection_label.setString(oss.str());
                intersection_label.setCharacterSize(12);
                intersection_label.setFillColor(sf::Color::Black);

                sf::FloatRect textBounds = intersection_label.getLocalBounds();
                sf::RectangleShape labelBg;
                labelBg.setSize(sf::Vector2f(textBounds.size.x + 8.0f, textBounds.size.y + 8.0f));
                labelBg.setFillColor(sf::Color(255, 255, 255, 200));
                labelBg.setOutlineColor(sf::Color::Black);
                labelBg.setOutlineThickness(1.0f);
                // Sol taraftan başlasın diye origin'i sol üste al
                labelBg.setOrigin(sf::Vector2f(0.0f, textBounds.size.y / 2.0f));

                // Etiket sarı noktanın sağında olsun (12 piksel boşluk)
                sf::Vector2f label_pos = intersection_pos;
                label_pos.x += 12.0f; // Sarı noktanın sağı
                label_pos.y += 0.0f;  // Dikey olarak ortalı

                labelBg.setPosition(label_pos);
                intersection_label.setPosition(sf::Vector2f(label_pos.x + 4.0f, label_pos.y - textBounds.size.y / 2.0f));

                window.draw(labelBg);
                window.draw(intersection_label);

                // Mesafe Etiketi (Kırmızı çizginin ortasında, 1.90m formatında)
                sf::Text dist_label(font);
                std::ostringstream dist_oss;
                dist_oss << std::fixed << std::setprecision(2) << intersection.distance_to_robot << "m";
                dist_label.setString(dist_oss.str());
                dist_label.setCharacterSize(12);
                dist_label.setFillColor(sf::Color::Black);

                sf::FloatRect distBounds = dist_label.getLocalBounds();
                // DÜZELTME: .size.x ve .size.y kullanıldı
                dist_label.setOrigin(sf::Vector2f(distBounds.size.x / 2.0f, distBounds.size.y / 2.0f + 2.0f));

                sf::RectangleShape distLabelBg;
                distLabelBg.setSize(sf::Vector2f(distBounds.size.x + 8.0f, distBounds.size.y + 8.0f));
                distLabelBg.setFillColor(sf::Color(255, 255, 0));
                distLabelBg.setOutlineColor(sf::Color::Black);
                distLabelBg.setOutlineThickness(1.0f);
                distLabelBg.setOrigin(distLabelBg.getSize() / 2.0f);

                sf::Vector2f mid_point = (robot_pos + intersection_pos) / 2.0f;
                dist_label.setPosition(mid_point);
                distLabelBg.setPosition(mid_point);

                window.draw(distLabelBg);
                window.draw(dist_label);
            }
            intersection_id_counter++;
        }

        // Robot (kırmızı daire)
        sf::CircleShape robot(8.0f);
        robot.setFillColor(sf::Color::Red);
        robot.setOutlineColor(sf::Color::Black);
        robot.setOutlineThickness(1.0f);
        robot.setOrigin(sf::Vector2f(8.0f, 8.0f));
        robot.setPosition(toScreenCoord(ROBOT_X, ROBOT_Y));
        window.draw(robot);

        // Bilgi Panelini (Legend) çiz
        if (!font.getInfo().family.empty())
        {
            float legend_x = WINDOW_SIZE + 20.0f;
            float current_y = 20.0f;
            float line_height_simple = 25.0f;
            float line_height_double = 40.0f;

            // 1. Tum Noktalar
            sf::CircleShape allPointsIcon(5.0f);
            allPointsIcon.setFillColor(sf::Color(190, 220, 255, 150));
            drawLegendEntry(window, font, legend_x, current_y, allPointsIcon, "Tum Noktalar");
            current_y += line_height_simple;

            // 2. Robot
            sf::CircleShape robotIcon(5.0f);
            robotIcon.setFillColor(sf::Color::Red);
            robotIcon.setOutlineColor(sf::Color::Black);
            robotIcon.setOutlineThickness(1.0f);
            drawLegendEntry(window, font, legend_x, current_y, robotIcon, "Robot");
            current_y += line_height_simple + 10.0f;

            // 3. Segmentler (Dinamik)
            for (size_t i = 0; i < segments.size(); ++i)
            {
                const auto &seg = segments[i];
                std::string id_str = "d" + std::to_string(i + 1);

                sf::RectangleShape lineIcon(sf::Vector2f(15.0f, 3.0f));
                lineIcon.setFillColor(sf::Color(34, 139, 34));
                lineIcon.setPosition(sf::Vector2f(legend_x, current_y + 10.0f));
                window.draw(lineIcon);
                sf::CircleShape pointIcon(3.0f);
                pointIcon.setFillColor(sf::Color::Green);
                pointIcon.setPosition(sf::Vector2f(legend_x + 5.0f, current_y + 7.0f));
                window.draw(pointIcon);

                double len = std::sqrt(pow(seg.x2 - seg.x1, 2) + pow(seg.y2 - seg.y1, 2));
                std::ostringstream oss_line1, oss_line2;
                oss_line1 << id_str << " noktalari (" << seg.inlier_count << " nokta)";
                oss_line2 << id_str << " (" << std::fixed << std::setprecision(2) << len << "m)";

                sf::Text tempText(font);
                drawLegendEntry(window, font, legend_x, current_y, pointIcon, oss_line1.str(), oss_line2.str());
                current_y += line_height_double;
            }
            current_y += 10.0f;

            // 4. Kesisim
            sf::CircleShape crossPlaceholder(5.0f, 4);
            crossPlaceholder.setFillColor(sf::Color::Yellow);
            drawLegendEntry(window, font, legend_x, current_y, crossPlaceholder, " 60 Derece + Kesisim");
            current_y += line_height_simple;

            // 5. Mesafe Cizgisi
            sf::RectangleShape dashIcon(sf::Vector2f(15.0f, 2.0f));
            dashIcon.setFillColor(sf::Color::Red);
            drawLegendEntry(window, font, legend_x, current_y, dashIcon, "Mesafe Cizgisi");
            current_y += line_height_simple;
        }

        window.display();
    }
}
// !!! GÖRSELLEŞTİRME BÖLÜMÜ SONU !!!

// Helper: get directory of the running executable
static std::string getExecutableDir()
{
#ifdef _WIN32
    char buffer[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, buffer, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
        return std::string();
    std::string full(buffer, buffer + len);
    size_t pos = full.find_last_of("\\/");
    if (pos == std::string::npos)
        return std::string();
    return full.substr(0, pos);
#else
    return std::string();
#endif
}

// Helper: download URL to file. Use libcurl when available; on Windows fall back to URLDownloadToFile.
#ifdef USE_LIBCURL
static bool downloadToFile(const std::string &url, const std::string &outPath)
{
    CURL *curl = curl_easy_init();
    if (!curl)
    {
        std::cerr << "curl_easy_init() failed\n";
        return false;
    }

    FILE *fp = fopen(outPath.c_str(), "wb");
    if (!fp)
    {
        std::cerr << "Failed to open output file for writing: " << outPath << "\n";
        curl_easy_cleanup(curl);
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, nullptr);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    CURLcode res = curl_easy_perform(curl);
    fclose(fp);
    if (res != CURLE_OK)
    {
        std::cerr << "libcurl error: " << curl_easy_strerror(res) << "\n";
        curl_easy_cleanup(curl);
        return false;
    }

    curl_easy_cleanup(curl);
    return true;
}
#else
#ifdef _WIN32
#include <urlmon.h>
#pragma comment(lib, "urlmon.lib")
static bool downloadToFile(const std::string &url, const std::string &outPath)
{
    HRESULT hr = URLDownloadToFileA(NULL, url.c_str(), outPath.c_str(), 0, NULL);
    if (hr != S_OK)
    {
        std::cerr << "URLDownloadToFile failed, HRESULT=" << std::hex << hr << std::dec << "\n";
        return false;
    }
    return true;
}
#else
static bool downloadToFile(const std::string &url, const std::string &outPath)
{
    (void)url;
    (void)outPath;
    std::cerr << "downloadToFile: no implementation for this platform\n";
    return false;
}
#endif
#endif

static void printMenu()
{
    std::cout << "\nLidar TOML kaynagini secin:\n";
    std::cout << "0 - Varsayilan yerel: scan_data_NaN.toml\n";
    std::cout << "1 - http://abilgisayar.kocaeli.edu.tr/lidar1.toml\n";
    std::cout << "2 - http://abilgisayar.kocaeli.edu.tr/lidar2.toml\n";
    std::cout << "3 - http://abilgisayar.kocaeli.edu.tr/lidar3.toml\n";
    std::cout << "4 - http://abilgisayar.kocaeli.edu.tr/lidar4.toml\n";
    std::cout << "5 - http://abilgisayar.kocaeli.edu.tr/lidar5.toml\n";
    std::cout << "6 - Manuel URL gir\n";
    std::cout << "7 - Yerel dosya yolu gir\n";
    std::cout << "Seciminizi girin: ";
}

int main()
{
    const std::vector<std::string> urls = {
        "http://abilgisayar.kocaeli.edu.tr/lidar1.toml",
        "http://abilgisayar.kocaeli.edu.tr/lidar2.toml",
        "http://abilgisayar.kocaeli.edu.tr/lidar3.toml",
        "http://abilgisayar.kocaeli.edu.tr/lidar4.toml",
        "http://abilgisayar.kocaeli.edu.tr/lidar5.toml"};

    SimpleTomlParser config;
    printMenu();
    std::string choiceLine;
    if (!std::getline(std::cin, choiceLine))
    {
        std::cerr << "Girdi okunamadi." << std::endl;
        return -1;
    }
    int choice = 0;
    try
    {
        choice = std::stoi(choiceLine);
    }
    catch (...)
    {
        choice = -1;
    }

    bool loaded = false;
    std::string exeDir = getExecutableDir();
    std::string tempPath = exeDir.empty() ? "downloaded.toml" : (exeDir + "\\downloaded.toml");

    if (choice == 0)
    {
        loaded = config.loadFromFile("scan_data_NaN.toml");
    }
    else if (choice >= 1 && choice <= 5)
    {
        std::string url = urls[choice - 1];
        std::cout << "Indiriliyor: " << url << std::endl;
        if (downloadToFile(url, tempPath))
        {
            std::cout << "Indirme basarili, yukleniyor...\n";
            loaded = config.loadFromFile(tempPath);
        }
        else
        {
            std::cerr << "Uzak sunucuya baglanamadi veya indirme basarisiz. Yedek yerel dosya deneniyor...\n";
            std::string fallback = "toml_files/lidar" + std::to_string(choice) + ".toml";
            loaded = config.loadFromFile(fallback);
        }
    }
    else if (choice == 6)
    {
        std::cout << "URL girin: ";
        std::string url;
        if (!std::getline(std::cin, url))
            return -1;
        if (downloadToFile(url, tempPath))
            loaded = config.loadFromFile(tempPath);
    }
    else if (choice == 7)
    {
        std::cout << "Dosya yolu girin: ";
        std::string path;
        if (!std::getline(std::cin, path))
            return -1;
        loaded = config.loadFromFile(path);
    }
    else
    {
        std::cerr << "Gecersiz secim." << std::endl;
        return -1;
    }

    if (!loaded)
    {
        std::cerr << "HATA: TOML verisi yuklenemedi." << std::endl;
        return -1;
    }

    double angle_min = config.getDouble("scan.angle_min", -M_PI);
    double angle_max = config.getDouble("scan.angle_max", M_PI);
    double angle_increment = config.getDouble("scan.angle_increment", 0.0174533);
    double range_min = config.getDouble("scan.range_min", 0.1);
    double range_max = config.getDouble("scan.range_max", 3.0);
    std::vector<double> raw_ranges = config.getArray("scan.ranges");

    std::cout << "=== TOML Dosyasindan Yuklenen Parametreler ===\n";
    std::cout << "angle_min: " << angle_min << " rad\n";
    std::cout << "angle_max: " << angle_max << " rad\n";
    std::cout << "angle_increment: " << angle_increment << " rad\n";
    std::cout << "range_min: " << range_min << " m\n";
    std::cout << "range_max: " << range_max << " m\n";
    std::cout << "ranges array size: " << raw_ranges.size() << " eleman\n";
    std::cout << "================================================\n\n";

    RangeParams filter_params = {range_min, range_max, angle_min, angle_max, angle_increment};
    std::vector<Point> initial_data = ConvertToPoints(raw_ranges, filter_params);

    size_t MIN_INLIERS = 8;
    double THRESHOLD = 0.15;
    int MAX_ITERATIONS = 600;
    double MAX_POINT_GAP = 0.13;
    INTERSECTION_TOLERANCE = 0.30;

    std::vector<SegmentResult> segment_list = detectLines(
        initial_data,
        MIN_INLIERS,
        THRESHOLD,
        MAX_ITERATIONS,
        MAX_POINT_GAP);

    std::cout << "--- Tespit Edilen Dogru Segmentleri ---\n";
    std::cout << "Toplam Nokta Sayisi: " << initial_data.size() << "\n";
    std::cout << "Toplam Segment Sayisi: " << segment_list.size() << "\n";

    std::vector<IntersectionPoint> valid_intersections = findValidIntersections(
        segment_list,
        60.0,
        ROBOT_X,
        ROBOT_Y);

    // Yazdir: bulunan gecerli kesisim sayisi
    std::cout << "Toplam Kesisim Sayisi: " << valid_intersections.size() << "\n";

    visualize_lidar_data(initial_data, segment_list, valid_intersections);

    return 0;
}