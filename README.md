In this project, data obtained from the LIDAR sensor will be read from a file, and various geometric analyses will be performed on these points. The goal is to read and filter the given file, identify lines from the given points, find the intersection points of these lines, and calculate the intersection points of line pairs with specific angles and the distance between these points and the robot's position. All of these processes will also be displayed graphically.

1 - Toml File Converter 
We converted lidar data from a TOML file into a format we can read as standard data. We didn't use any libraries for this process.

2 - Line Detection 
Lines are determined from the points read by examining the geometric relationships between them. Algorithms such as RANSAC or PCA are generally used for this. The goal is to group points thought to lie on the same line within the scattered point cloud and derive correct equations from these groups. A minimum of eight points is considered a line.

3 - İntersection Analysis 
The detected lines are checked to see if they intersect. For each pair of lines, if they do, the intersection point is found.

4 - Angle Calculation
Angles between intersecting lines will be calculated. Line pairs with a specific angle (e.g., 60 degrees or greater) will be selected. This is because charging stations are built on an incline.

5 - Distance Between Central Station
The distance between the intersection point of the selected lines and the robot's position will be calculated based on the angle.

Main
We are going to combine all the modules that we described above. 




