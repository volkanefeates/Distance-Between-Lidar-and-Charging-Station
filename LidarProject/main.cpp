#include <iostream>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <random>
#include <numeric>
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>
#include <optional>
#include <iterator>
#include <SFML/Graphics.hpp>

// M_PI tanımlı olmayabileceği için eklenmiştir.
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// --- YAPILAR (STRUCTS) ---
struct Point
{
    double x;
    double y;
};

struct RangeParams
{
    double range_min;
    double range_max;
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

// --- HAM VERİ ÖRNEĞİ VE PARAMETRELER ---
std::vector<double> Ranges()
{
    return std::vector<double>{
        1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
        -1.0, -1.0, 999.0, -999.0, -1.0,
        1.5, 1.51, 1.49, 1.52, 1.48, 1.53, 1.47, 1.54, 1.46, 1.55,
        1.45, 1.56, 1.44, 1.57, 1.43, 1.58, 1.42, 1.59, 1.41, 1.6,
        -1.0, -1.0, -1.0, 1.5, 1.51, 1.49, 1.52, 1.48, 1.53, 1.47, 1.54, 1.46, 1.55,
        1.45, 1.56, 1.44, 1.57, 1.43, 1.58, 1.42, 1.59,
        -1.0, -1.0, -1.0, 1.4, 1.41, 1.39, 1.42, 1.38, 1.43, 1.37, 1.44, 1.36, 1.45,
        1.35, 1.46, 1.34, 1.47, 1.33, -1.0, -1.0, -1.0,
        1.6, 1.61, 1.59, 1.62, 1.58, 1.63, 1.57, 1.64, 1.56, 1.65,
        1.55, 1.66, -1.0, -1.0, -1.0,
        1.3, 1.31, 1.29, 1.32, 1.28, 1.33, 1.27, 1.34, 1.26, 1.35,
        -1.0, -1.0, -1.0, 1.7, 1.71, 1.69, 1.72, 1.68, 1.73, 1.67, 1.74,
        2.8, 1.1, 2.2, 1.9, 2.5, 1.2, 2.1, 1.8, 2.7, 1.3,
        2.4, 1.6, 2.9, 1.0, 2.3, 1.7, 2.6, 1.4, 2.0, 1.5,
        2.8, 1.2, 2.1, 1.9, 2.4, 1.6, 2.7, 1.3, 2.0, 1.0,
        2.5, 1.8, 2.9, 1.4, 2.2, 1.7, 2.6, 1.1, 2.3, 1.5,
        -1.0, 999.0, 0.1, 3.8, -1.0, -999.0, 0.15, 4.2,
        -1.0, 999.0, 0.05, 3.9, -1.0, 4.3, -999.0, 0.19,
        -1.0, 999.0, 3.5, 0.08, -1.0, 4.1, -999.0, 0.12,
        1.8, 2.6, 1.4, 2.2, 1.1, 2.9, 1.7, 2.5, 1.3, 2.1,
        1.9, 2.7, 1.5, 2.3, 1.2, 2.8, 1.6, 2.4, 1.0, 2.0,
        2.5, 1.7, 2.1, 1.3, 2.8, 1.9, 2.4, 1.5, 2.0, 1.1,
        1.8, 2.6, 1.4, 2.2, 1.0, 2.8, 1.6, 2.4, 1.2, 2.0,
        -1.0, 999.0, -1.0, -999.0, -1.0, 999.0, -1.0, -1.0,
        0.05, 3.9, 0.18, 4.6, 0.11, 3.1, 0.16, 4.8,
        -1.0, 999.0, -1.0, -999.0, -1.0, 999.0, -1.0, -1.0,
        2.2, 1.8, 2.6, 1.4, 2.0, 1.6, 2.8, 1.2, 2.4, 1.0,
        1.9, 2.7, 1.5, 2.3, 1.1, 2.9, 1.7, 2.5, 1.3, 2.1,
        2.5, 1.7, 2.1, 1.3, 2.8, 1.9, 2.4, 1.5, 2.0, 1.1,
        1.8, 2.6, 1.4, 2.2, 1.0, 2.8, 1.6, 2.4, 1.2, 2.0,
        2.3, 1.9, 2.7, 1.5, 2.1, 1.1, 2.9, 1.7, 2.5, 1.3,
        1.6, 2.4, 1.2, 2.8, 1.8, 2.2, 1.4, 2.6, 1.0, 2.0,
        -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0,
        -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0,
        -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0,
        -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0};
}

RangeParams FilterParams()
{
    return RangeParams{
        .range_min = 0.1,
        .range_max = 3.0,
        .angle_increment = 0.0174533};
}

// --- KOORDİNAT DÖNÜŞÜMÜ (Değiştirilmedi) ---
std::vector<Point> ConvertToPoints(
    const std::vector<double> &raw_ranges,
    const RangeParams &params)
{
    std::vector<Point> points;

    auto is_invalid_range = [&](double val)
    {
        return val < params.range_min || val > params.range_max || std::abs(val) >= 999.0 || val <= 0.0;
    };
    double current_angle = 0.0;
    for (size_t i = 0; i < raw_ranges.size(); ++i)
    {
        const double range_i = raw_ranges[i];
        if (is_invalid_range(range_i))
        {
            current_angle += params.angle_increment;
            continue;
        }
        double x = range_i * std::cos(current_angle);
        double y = range_i * std::sin(current_angle);
        points.push_back({x, y});
        current_angle += params.angle_increment;
    }
    return points;
}

// --- RANSAC GÖVDESİ (Değiştirilmedi) ---
class RANSAC_Core
{
public:
    RANSAC_Core() { random_generator.seed(std::random_device{}()); }

    std::pair<LineModel, std::vector<int>> find_best_model(
        const std::vector<Point> &points,
        size_t min_inliers_count,
        double distance_threshold,
        int max_iterations);

    // Public wrapper so external code (e.g. detectLines) can refine a model from points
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

// --- SEGMENTASYON (detectLines - Değiştirilmedi) ---
std::vector<SegmentResult> detectLines(
    const std::vector<Point> &data,
    size_t min_inliers_count,
    double distance_threshold,
    int max_iterations,
    double max_point_gap)
{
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

            // Segment bitirme: ardışık değilse direkt bitir, ardışıksa sadece mesafe kontrolü yap
            bool should_break = !is_consecutive || (is_consecutive && dist > max_point_gap);

            if (should_break)
            {
                size_t segment_length = k - segment_start_idx;
                if (segment_length >= min_inliers_count)
                {
                    // collect points for this contiguous subsegment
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

                    // fit a refined model using the inliers (PCA / TLS)
                    LineModel seg_model = ransac.refit_model_public(segment_points);

                    // direction vector along the line = perpendicular to normal (A,B)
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

                    // compute centroid to project relative to
                    double cx = 0.0, cy = 0.0;
                    for (const auto &pp : segment_points)
                    {
                        cx += pp.x;
                        cy += pp.y;
                    }
                    cx /= double(segment_points.size());
                    cy /= double(segment_points.size());

                    // Projeksiyon ile uçları hesapla AMA gerçek nokta sınırlarını aşma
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

                    // Uçları projeksiyon ile oluştur (noktaların tam üzerinden geçer)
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

// !!! GÖRSELLEŞTİRME BÖLÜMÜ BAŞLANGICI (TAMAMI YENİLENDİ) !!!
// --- YENİ SABİTLER ---
constexpr int WINDOW_SIZE = 800;          // Pencere boyutu (pixel)
constexpr float WORLD_SIZE_METERS = 6.0f; // Dünya koordinat sisteminde gösterilecek alan (6m x 6m)
constexpr float SCALE_FACTOR = 130.0f;    // Pixel/Metre oranı (100 → 140, yakınlaştırma yapıldı)
constexpr float ROBOT_X = 0.0f;           // Robotun dünya merkezindeki x konumu
constexpr float ROBOT_Y = 0.0f;           // Robotun dünya merkezindeki y konumu

sf::Vector2f toScreenCoord(double world_x, double world_y)
{
    // Dünya koordinatlarını ekranın ortasına göre hizala
    float screen_x = (float)world_x * SCALE_FACTOR + WINDOW_SIZE / 2.0f;
    // Y ekseni SFML'de yukarı doğru negatif olduğu için ters çevrildi
    float screen_y = WINDOW_SIZE / 2.0f - (float)world_y * SCALE_FACTOR;
    return sf::Vector2f(screen_x, screen_y);
}

void visualize_lidar_data(
    const std::vector<Point> &all_raw_points,
    const std::vector<SegmentResult> &segments)
{
    sf::Font font;
    // Font dosyasını proje klasörüne koyup göreceli yol kullanmak daha iyidir,
    // ama şimdilik Windows yolunu kullanıyoruz.
    if (!font.openFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cerr << "Hata: Font dosyasi yuklenemedi! Etiketler olmayacak." << std::endl;
    }

    sf::RenderWindow window(
        sf::VideoMode(sf::Vector2u(WINDOW_SIZE, WINDOW_SIZE)),
        "Lidar Segment Tespiti - SFML (6x6m Harita)");
    window.setFramerateLimit(60); // CPU kullanımını düşürür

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

        // --- 1 Metrelik Izgara Çizgileri ---
        for (float i = -WORLD_SIZE_METERS / 2.0f; i <= WORLD_SIZE_METERS / 2.0f; i += 1.0f)
        {
            sf::Color gridColor(220, 220, 220); // Açık gri

            // Dikey çizgiler
            sf::Vertex vertical_line[2];
            vertical_line[0].position = toScreenCoord(i, -WORLD_SIZE_METERS / 2.0f);
            vertical_line[0].color = gridColor;
            vertical_line[1].position = toScreenCoord(i, WORLD_SIZE_METERS / 2.0f);
            vertical_line[1].color = gridColor;
            window.draw(vertical_line, 2, sf::PrimitiveType::Lines);

            // Yatay çizgiler
            sf::Vertex horizontal_line[2];
            horizontal_line[0].position = toScreenCoord(-WORLD_SIZE_METERS / 2.0f, i);
            horizontal_line[0].color = gridColor;
            horizontal_line[1].position = toScreenCoord(WORLD_SIZE_METERS / 2.0f, i);
            horizontal_line[1].color = gridColor;
            window.draw(horizontal_line, 2, sf::PrimitiveType::Lines);
        }

        // --- 6x6 Metrelik Çerçeve Çizimi ---
        // (Not: Izgaranın üzerine çizerek daha belirgin olmasını sağlıyoruz)
        sf::RectangleShape frame;
        frame.setSize(sf::Vector2f(WINDOW_SIZE, WINDOW_SIZE));
        frame.setPosition(sf::Vector2f(0.0f, 0.0f)); // Ekranın sol üst köşesi
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(sf::Color::Black);
        frame.setOutlineThickness(2.0f);
        window.draw(frame);

        // Arka plandaki tüm noktaları çiz (henüz bir segmente atanmamış noktalar)
        for (const auto &p : all_raw_points)
        {
            sf::CircleShape point(4.0f); // Nokta boyutu artırıldı (1.5 → 4.0)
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
            line_rect.setFillColor(sf::Color(34, 139, 34)); // Koyu yeşil
            line_rect.setOrigin(sf::Vector2f(0.0f, LINE_THICKNESS / 2.0f));
            line_rect.setPosition(screen_start);
            line_rect.setRotation(sf::degrees(angle_deg));
            window.draw(line_rect);

            // endpoint markers removed per user request

            if (!font.getInfo().family.empty())
            {
                sf::Text label(font);
                label.setString("d" + std::to_string(segment_id));
                label.setCharacterSize(14);
                label.setFillColor(sf::Color::Black);
                sf::Vector2f screen_center((screen_start.x + screen_end.x) / 2.0f, (screen_start.y + screen_end.y) / 2.0f);
                sf::FloatRect text_bounds = label.getLocalBounds();
                label.setOrigin(sf::Vector2f(text_bounds.size.x / 2.0f, text_bounds.size.y / 2.0f));
                label.setPosition(screen_center);
                window.draw(label);
            }

            segment_id++;
        }

        // Robotu en son çizerek her şeyin üzerinde görünmesini sağla
        sf::CircleShape robot(8.0f); // Robot boyutu artırıldı (5.0 → 8.0)
        robot.setFillColor(sf::Color::Red);
        robot.setOrigin(sf::Vector2f(8.0f, 8.0f));
        robot.setPosition(toScreenCoord(ROBOT_X, ROBOT_Y));
        window.draw(robot);

        window.display();
    }
}
// !!! GÖRSELLEŞTİRME BÖLÜMÜ SONU !!!

// --- MAIN FONKSİYONU ---
int main()
{
    std::vector<double> raw_ranges = Ranges();
    RangeParams filter_params = FilterParams();
    std::vector<Point> initial_data = ConvertToPoints(raw_ranges, filter_params);

    size_t MIN_INLIERS = 8;
    double THRESHOLD = 0.08; // RANSAC doğru bulma hassasiyeti (orta değer)
    int MAX_ITERATIONS = 400;
    double MAX_POINT_GAP = 0.2; // Segment içi ardışık nokta mesafe sınırı

    std::vector<SegmentResult> segment_list = detectLines(
        initial_data,
        MIN_INLIERS,
        THRESHOLD,
        MAX_ITERATIONS,
        MAX_POINT_GAP);

    std::cout << "--- Tespit Edilen Dogru Segmentleri ---\n";
    std::cout << "Toplam Nokta Sayisi: " << initial_data.size() << "\n";
    std::cout << "Toplam Segment Sayisi: " << segment_list.size() << "\n";
    std::cout << "----------------------------------------------------------------------\n";
    std::cout << " ID |     X1   |     Y1   |     X2   |     Y2   | INLIERS\n";
    std::cout << "----|----------|----------|----------|----------|----------\n";

    int id = 1;
    for (const auto &seg : segment_list)
    {
        std::cout << std::setw(3) << id++ << " | "
                  << std::setw(8) << std::fixed << std::setprecision(4) << seg.x1 << " | "
                  << std::setw(8) << std::fixed << std::setprecision(4) << seg.y1 << " | "
                  << std::setw(8) << std::fixed << std::setprecision(4) << seg.x2 << " | "
                  << std::setw(8) << std::fixed << std::setprecision(4) << seg.y2 << " | "
                  << std::setw(8) << seg.inlier_count;
        std::cout << "\n";
    }

    visualize_lidar_data(initial_data, segment_list);

    return 0;
}