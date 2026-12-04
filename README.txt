Flipper Zero app: My App
Made in shadebox.net

To get the .fap app file:

Option A - on your computer
1. Install Python 3, then run:  pip install ufbt
2. Open a terminal in this folder (it has application.fam and my_app.c)
3. Run:  ufbt
   This makes dist/my_app.fap
4. Run it on a Flipper connected by USB:  ufbt launch
   Or copy the .fap to the SD card folder apps/Games/ and open it from the Apps menu.

Option B - build online with GitHub
1. Put this folder in a new GitHub repository.
2. The included workflow in .github/workflows/build.yml builds the .fap on every push.
3. Download it from the Actions tab > the latest run > Artifacts.

Flipper Zero is a trademark of Flipper Devices Inc. This project is not made by or connected to Flipper Devices Inc.
