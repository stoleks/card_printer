Reorganize how card editor work :
- add a contour to the position of model part (like debug mode in gui)
- when saving cards, generate a csv with all required data (user can choose to edit visually or through csv) ; 
- change card render in app so that they are contained in the window and can be scrolled 
  - fuse gui and cardGui to achieve that simply.
  - Add gui texture in the texture collage for that
- automatically compute a reasonable position for cards in the render window ;
  - should be done with the fusion of gui texture and cards texture
- add a droplist under the text for texture selection with all the available textures (the one in the images folder) ;
- merge CardFingerPrint and CardElements
