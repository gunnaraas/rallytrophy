# Attempt history: src/loading_screen.cpp

## Notes moved from the source (2027-01-01)

### LoadingScreen::LoadingScreen (0x4a8ae0)

Tint goes through the file's SetColor setter first, zero stores before the argument stores,
screen size read into float locals at the top, both corners written last.

### LoadingScreen::Load (0x4a8cc0)

No imageWidth/imageHeight locals; cursors advance by the clamped sizes; sprite fields written as
tiles[index].field.
