# Motion-Adaptive Seam Carving System

## Quick Start

### 1. Build the System
```bash
mkdir build && cd build
cmake ..
make
```

### 2. Run Main Application (Live Camera)
```bash
./seamCarvingApp
```
- Uses your front camera in real-time
- Shows original feed and seam-carved result side by side
- Progressive seam removal with configurable target width
- Press 'q' or ESC to quit

### 3. Test with Camera (Custom Width Reduction)
```bash
./cameraTest [width_ratio]
```
- `width_ratio`: Target width as ratio (0.1-1.0, default 0.7)
- Examples:
  - `./cameraTest 0.5` - Remove 50% of width
  - `./cameraTest 0.8` - Keep 80% of width

### 4. Test with Video Files
```bash
./videoTest [video_path] [width_ratio]
```
- Automatically searches `../data/` folder if no video specified
- Supports: .mp4, .avi, .mov, .mkv, .wmv, .flv
- Examples:
  - `./videoTest` - Auto-find videos, use 50% width
  - `./videoTest 0.3` - Auto-find videos, keep 30% width
  - `./videoTest video.mp4 0.6` - Specific video, keep 60% width
  - `./videoTest video.mp4` - Specific video, default 50% width

## File Structure
```
├── build/              # Build directory
├── data/              # Put video files here for testing
│   ├── sample1.mp4
│   ├── sample2.avi
│   └── ...
├── src/               # Source code
│   ├── algorithms/    # Seam carving, energy calculation
│   ├── core/         # Data structures, pixel management
│   ├── output/       # Display controllers
│   ├── threads/      # Display and retarget threads
│   └── utils/        # Configuration, logging, frame processing
├── tests/            # Test executables
└── config.ini        # Configuration file
```

## Adding Test Videos

1. Create `data` folder in project root (same level as `src/`)
2. Add video files (.mp4, .avi, .mov, etc.)
3. Run `./videoTest` to auto-detect and test all videos

## Controls & Usage

### Interactive Controls
- **'q' or ESC**: Quit any application
- **Windows**: 
  - "Original": Full resolution input
  - "Packed/Seam Carved": Real-time carved result

### Width Ratio Parameter
- **0.1**: Keep 10% of width (aggressive carving)
- **0.5**: Keep 50% of width (moderate carving)  
- **0.8**: Keep 80% of width (gentle carving)
- **1.0**: Keep 100% of width (no carving)

## Build Targets

### Available Make Targets
```bash
make seamCarvingApp    # Build main application
make cameraTest        # Build camera test
make videoTest         # Build video test

make run_app          # Build and run main app
make test_camera      # Build and run camera test  
make test_video       # Build and run video test
```

## Configuration

Edit `config.ini` to customize:

```ini
[frequencies]
display_fps=60.0           # Display refresh rate
optical_flow_fps=4.0       # Motion detection (future)
seam_carving_fps=2.0       # Seam removal rate

[algorithm]
decay_min=0.8             # Energy decay parameters
decay_max=0.95
importance_alpha=0.7      # Sobel vs motion weight
importance_beta=0.3

[debug]
enable_logging=true       # Enable debug output
log_level=INFO           # DEBUG, INFO, WARN, ERROR
```

## Performance

- **Main app**: Real-time camera at 30fps input, 60fps display
- **Video test**: Respects original video FPS with seam carving overlay
- **Memory**: ~12-14MB heap allocation per frame for image buffers
- **Threading**: 3 threads (main input, display output, seam carving)

## Algorithm Features

### Forward Energy Seam Carving
- **3-path cost evaluation**: Considers left, center, right seam directions
- **Dynamic programming**: Bottom-up energy accumulation
- **Real-time removal**: Progressive width reduction
- **Content-aware**: Preserves important visual features

### Technical Implementation
- **Synchronized data structures**: Coordinate maps and pixel arrays stay consistent
- **Left-packed arrangement**: Removed pixels don't create holes
- **Thread-safe operation**: Mutex protection for shared data
- **Configurable targeting**: User-specified width reduction ratios

## Examples

### Quick Test Workflow
```bash
# Build everything
mkdir build && cd build && cmake .. && make

# Test with your camera (keep 70% width)
./cameraTest 0.7

# Add some videos to data folder, then test them
mkdir ../data
cp /path/to/your/videos/* ../data/
./videoTest 0.4  # Test all videos, keep 40% width

# Run main application
./seamCarvingApp
```

### Advanced Usage
```bash
# Test specific video with gentle carving
./videoTest holiday_video.mp4 0.9

# Aggressive carving for dramatic effect
./cameraTest 0.2

# Default behavior (50% width reduction)
./videoTest
```

## Troubleshooting

### Common Issues
- **No camera detected**: Check camera permissions and device availability
- **Video not found**: Ensure video files are in `../data/` folder relative to build directory
- **Build errors**: Ensure OpenCV and CMake are properly installed
- **Performance issues**: Reduce target FPS in config.ini or use smaller input resolution

### Debug Output
Set `enable_logging=true` in config.ini for detailed debug information about:
- Frame processing rates
- Seam removal progress  
- Memory allocation
- Thread synchronization