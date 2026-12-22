# Third-party components

The Windows package includes two unmodified files from the MediaPipe project.

| File | Source | SHA-256 |
| --- | --- | --- |
| libmediapipe.dll | [MediaPipe 0.10.32, Windows x64 wheel](https://pypi.org/project/mediapipe/0.10.32/) | 6dbb21a391cf79bead3d82eFB00d02b3638435340c950545042b83194a5b87e7 |
| face.task | [Google Face Landmarker, float16, revision 1](https://storage.googleapis.com/mediapipe-models/face_landmarker/face_landmarker/float16/1/face_landmarker.task) | 64184e229b263107bc2b804c6625db1341ff2bb731874b0bcc2fe6544e0bc9ff |

MediaPipe is developed by Google and the MediaPipe authors. The [Apache 2.0 license supplied with MediaPipe](MediaPipe-LICENSE.txt) is included. See the [Face Landmarker documentation](https://ai.google.dev/edge/mediapipe/solutions/vision/face_landmarker) for model details.

OBS Studio is installed separately. Zig is a build tool. Neither is included in the Windows ZIP.
