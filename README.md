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
./seam_carving_app
```
- Uses your front camera in real-time
- Shows original feed and seam-carved result
- Progressive seam removal simulation
- Press 'q' or ESC to quit

### 3. Run Tests (Video Files)
```bash
./test_display
```
- Looks for video files in `../data/` folder
- Supports: .mp4, .avi, .mov, .mkv, .wmv, .flv
- If no videos found, falls back to pattern test
- Each video plays for 10 seconds with seam carving simulation

## File Structure
```
├── build/           # Build directory
├── data/           # Put video files here for testing
│   ├── sample1.mp4
│   ├── sample2.avi
│   └── ...
├── src/            # Source code
└── tests/          # Test files
```

## Adding Test Videos

1. Create `data` folder in project root (same level as `src/`)
2. Add video files (.mp4, .avi, .mov, etc.)
3. Run `./test_display` to test with your videos

## Controls

- **'q' or ESC**: Quit application
- **Windows**: 
  - "Original Camera": Full resolution input
  - "Seam Carved": Progressively carved result

## Performance

- **Main app**: Real-time camera at 30fps input, 60fps display
- **Test**: Video playback with seam carving simulation
- **Memory**: ~143MB heap allocation for image buffers