//=========================================================
//  MusE
//  Linux Music Editor
//    $Id: pcanvas.h,v 1.11.2.4 2009/05/24 21:43:44 terminator356 Exp $
//  (C) Copyright 1999 Werner Schweer (ws@seh.de)
//  (C) Copyright 2011 Tim E. Real (terminator356 on users DOT sourceforge DOT net)
//
//  This program is free software; you can redistribute it and/or
//  modify it under the terms of the GNU General Public License
//  as published by the Free Software Foundation; version 2 of
//  the License, or (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program; if not, write to the Free Software
//  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
//
//=========================================================

#ifndef __PCANVAS_H__
#define __PCANVAS_H__

#include <set>
#include <list>
#include <map>
#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QUuid>

#include "type_defs.h"
#include "canvas.h"
#include "undo.h"
#include "track.h"
#include "ctrl.h"
#include "citem.h"
#include "pos.h"
#include "gconfig.h"


// Forward declarations:
class QDropEvent;
class QMouseEvent;
class QKeyEvent;
class QEvent;
class QDragEnterEvent;
class QLineEdit;
class QMenu;
class QPainter;

namespace MusECore {
class Xml;
class Track;
class MidiTrack;
class AudioTrack;
class Part;
class WavePart;
class MidiPart;
class PartList;
}

namespace MusEGui {

//---------------------------------------------------------
//   NPart
//    ''visual'' Part
//    wraps Parts with additional information needed
//    for displaying
//---------------------------------------------------------

class NPart : public PItem {
   protected:
      QUuid _serial;
   
   public:
      NPart(MusECore::Part*);
      NPart() { }
      const QString name() const     { return part()->name(); }
      void setName(const QString& s) { part()->setName(s); }
      MusECore::Track* track() const           { return part()->track(); }
      QUuid serial() { return _serial; }
      
      bool leftBorderTouches;  // Whether the borders touch other part borders. 
      bool rightBorderTouches;
      };

enum ControllerVals { doNothing, addNewController };

struct AutomationObject {
  // List of controller items that are SELECTED only.
  MusECore::AudioAutomationItemTrackMap currentCtrlFrameList;
  // The original frame of the current point.
  unsigned int currentFrame;
  // The working frame of the current point, which changes during moving.
  unsigned int currentWorkingFrame;
  double currentVal;
  // Whether the currentFrame, currentWorkingFrame and currentVal are valid.
  bool currentCtrlValid;
  // Current controller list. May be null.
  MusECore::CtrlList *currentCtrlList;
  // Current track. May be null.
  MusECore::Track *currentTrack;
  ControllerVals controllerState;
  QString currentText;
  bool breakUndoCombo;

  AutomationObject();
  void clear();
};

//---------------------------------------------------------
//   PartCanvas
//---------------------------------------------------------

enum PartOperations {
  OP_BASE_ENUM = 30000,
  OP_RENAME = OP_BASE_ENUM,
  OP_DELETE,
  OP_SPLIT,
  OP_GLUE,
  OP_CUT,
  OP_COPY,
  OP_GLUESELECTION,

  OP_DECLONE,
  OP_SAVEPARTTODISK,
  OP_FILEINFO,
  OP_SELECT_CLONES,
  OP_NORMALIZE,
  OP_PARTCOLORBASE,
  OP_ONE_PAST_END_ENUM = OP_PARTCOLORBASE + NUM_PARTCOLORS
};

enum AudioAutomationOperations {
  // Canvas::TOOLS_ID_BASE is 10000 (but it's private), so start this at 20000.
  AUTO_OP_BASE_ENUM = 20000,
  AUTO_OP_REMOVE = AUTO_OP_BASE_ENUM,
  AUTO_OP_NO_ERASE_MODE,
  AUTO_OP_ERASE_MODE,
  AUTO_OP_ERASE_RANGE_MODE,
  AUTO_OP_END_MOVE_MODE,
  AUTO_OP_ALIGN_TO_SELECTED,
  AUTO_OP_SET_DISCRETE,
  AUTO_OP_SET_INTERPOLATED,
  AUTO_OP_END_ENUM = AUTO_OP_SET_INTERPOLATED
};

class PartCanvas : public Canvas {
      Q_OBJECT
      int* _raster;
      MusECore::TrackList* tracks;

      QLineEdit* lineEditor;
      NPart* editPart;
      int curColorIndex;
      bool editMode;
      
      int _automationTopMargin;
      int _automationBottomMargin;
      int _automationPointRadius;
      int _automationPointExtraRadius;

      QElapsedTimer editingFinishedTime;

      AutomationObject automation;

      // Part volume handle. Geometry is in device (mapped) coordinates.
      // Fills the part rectangle, the y of the volume line and the handle rectangle for the given linear volume.
      // Returns false if the item can not have a volume handle.
      bool partVolumeGeometry(const CItem* item, double volume, QRect& partRect, int& lineY, QRect& handle) const;
      // Converts a device y position, relative to the part rectangle, to a linear volume.
      double partVolumeFromY(int devY, const QRect& partRect) const;
      // Returns the item whose volume handle is at the given position (in the event's coordinates), or nullptr.
      CItem* partVolumeHandleItem(const QPoint& pos) const;
      // The part whose volume handle is being dragged, or nullptr. The volume is only applied on release.
      MusECore::Part* _volDragPart;
      // The linear volumes before dragging started, of the dragged part and all other parts adjusted with it.
      std::map<const MusECore::Part*, double> _volDragOldValues;
      // The linear volumes currently being dragged to, for the same parts.
      std::map<const MusECore::Part*, double> _volDragValues;
      // The part whose volume handle the mouse is hovering over, or nullptr.
      const MusECore::Part* _volHoverPart;

      // Part fade in and fade out handles. Geometry is in device (mapped) coordinates.
      // Fills the part rectangle, the device x positions of the end of the fade in and the start of the fade out,
      //  and the handle rectangles, which are where the fade lines meet the volume line of the given volume. Returns false if the item can not have fade handles.
      bool partFadeGeometry(const CItem* item, double volume, unsigned int fadeIn, unsigned int fadeOut,
                            QRect& partRect, int& inX, int& outX, QRect& inHandle, QRect& outHandle) const;
      // Converts a device x position to a fade length in frames for the part, limited by the part length
      //  and the given length of the opposite fade.
      unsigned int partFadeFromX(const MusECore::Part* part, int devX, bool isFadeIn, unsigned int otherFade) const;
      // Returns the item whose fade handle is at the given position (in the event's coordinates), or nullptr.
      // Sets isFadeIn to which of the item's two handles it is.
      CItem* partFadeHandleItem(const QPoint& pos, bool& isFadeIn) const;
      // The part whose fade handle is being dragged, or nullptr. The fade is only applied on release.
      MusECore::Part* _fadeDragPart;
      // Whether the dragged handle is the fade in handle, otherwise it is the fade out handle.
      bool _fadeDragIsIn;
      // The fade lengths in frames before dragging started, of the dragged part and all other parts adjusted with it.
      std::map<const MusECore::Part*, unsigned int> _fadeDragOldValues;
      // The fade lengths in frames currently being dragged to, for the same parts.
      std::map<const MusECore::Part*, unsigned int> _fadeDragValues;
      // The part whose fade handle the mouse is hovering over, or nullptr, and which handle.
      const MusECore::Part* _fadeHoverPart;
      bool _fadeHoverIsIn;

      void updateSelectedItem(CItem* newItem, bool add, bool singleSelection);
      virtual void keyPress(QKeyEvent*);
      virtual void keyRelease(QKeyEvent* event);
      virtual bool mousePress(QMouseEvent*);
      virtual void mouseMove(QMouseEvent* event);
      virtual void mouseRelease(QMouseEvent*);
      virtual void viewMouseDoubleClickEvent(QMouseEvent*);
      virtual void leaveEvent(QEvent*e);
      virtual void drawItem(QPainter&, const CItem*, const QRect&, const QRegion& = QRegion());
      virtual void drawMoving(QPainter&, const CItem*, const QRect&, const QRegion& = QRegion());
      // As drawMoving() draws it: as high as the track at mp.
      QRect movingRect(const CItem* item, const QPoint& mp) const override
        { return QRect(mp.x(), mp.y(), item->width(), y2height(mp.y())); }
      virtual bool itemSelectionsChanged(MusECore::Undo* operations = 0, bool deselectAll = false);
      virtual QPoint raster(const QPoint&) const;
      virtual int y2pitch(int y) const;
      virtual int pitch2y(int p) const;
      virtual int y2height(int) const; 
      virtual inline int yItemOffset() const { return 0; }
      virtual CItem* newItem(const QPoint&, int);
      virtual void resizeItem(CItem*,bool, bool ctrl);
      virtual void newItem(CItem*,bool);
      virtual bool deleteItem(CItem*);
      virtual void renameItem(CItem*);
      virtual void moveCanvasItems(CItemMap&, int, int, DragType, MusECore::Undo&, bool rasterize = true);

      virtual void startDrag(CItem*, DragType);
      virtual void dragEnterEvent(QDragEnterEvent*);
      virtual void viewDropEvent(QDropEvent*);

      virtual QMenu* genItemPopup(CItem*);
      virtual void itemPopup(CItem*, int, const QPoint&);

      virtual QMenu* genAutomationPopup(QMenu* menu = nullptr);
      virtual void automationPopup(int);

      void glueItem(CItem* item);
      void splitItem(CItem* item, const QPoint&);

      void copy(MusECore::PartList*);
      void copy_in_range(MusECore::PartList*);
      // Copies audio automation controller graphs to the given xml object at the given level.
      // If useRange is false, uses only selected items from all tracks.
      // If useRange is true, all items from position p0 to p1 are used regardless of selection state,
      //  and if useAllTracks is true, uses all tracks, otherwise if specificTrack is valid, uses only
      //  that track, otherwise uses only selected tracks.
      // Returns true if anything was written to the xml.
      bool copyAudioAutomation(
        int level, MusECore::Xml& xml,
        bool useAllTracks,
        bool useRange,
        const MusECore::Track* specificTrack = nullptr,
        const MusECore::Pos& p0 = MusECore::Pos(), const MusECore::Pos& p1 = MusECore::Pos());

      enum paste_mode_t { PASTEMODE_MIX, PASTEMODE_MOVEALL, PASTEMODE_MOVESOME };

      void paste(bool clone = false, paste_mode_t paste_mode = PASTEMODE_MIX,
                 bool to_single_track=false, int amount=1, int raster=1536);
      void pasteAt(MusECore::Undo& operations, const QString&, MusECore::Track*, unsigned int, bool clone = false,
                             bool toTrack = true, unsigned int* finalPosPtr = nullptr,
                             std::set<MusECore::Track*>* affected_tracks = nullptr);
      void drawWaveSndFile(QPainter &p, MusECore::SndFileR &f, int samplePos, unsigned rootFrame,
                           unsigned startFrame, unsigned lengthFrames, int startY, int startX, int endX, int rectHeight, bool selected);
      void drawWavePart(QPainter&, const QRect&, MusECore::WavePart*, const QRect&, bool selected);
      void drawMidiPart(QPainter&, const QRect& rect, const MusECore::EventList& events,
                        MusECore::MidiTrack* mt, MusECore::MidiPart* midipart,
                        const QRect& r, int pTick, int from, int to, bool selected);
	    void drawMidiPart(QPainter&, const QRect& rect, MusECore::MidiPart* midipart,
                        const QRect& r, int from, int to, bool selected);
      MusECore::Track* y2Track(int) const;
      void drawAudioTrack(QPainter& p, const QRect& mr, const QRegion& vrg, const ViewRect& vbbox, MusECore::AudioTrack* track);
      void drawAutomationFills(QPainter& p, const QRect& r, MusECore::AudioTrack* track);
      void drawAutomation(QPainter& p, const QRect& r, MusECore::AudioTrack* track);
      void drawAutomationPoints(QPainter& p, const QRect& r, MusECore::AudioTrack* track);
      // Returns false if the point is beyond rr.right(), true otherwise.
      // currentFrame and newFrame can be different in the case of moving points. Otherwise they are the same.
      bool drawAutomationPoint(
        QPainter& p, const QRect& rr, const QPen& currentPen, const QPen& nonCurrentPen, int pointRadius,
        const MusECore::AudioTrack* t, const MusECore::CtrlList* cl, unsigned int currentFrame, unsigned int newFrame,
        double value, bool discrete, bool fullSize);
      // Returns false if the point is beyond rr.right(), true otherwise.
      // currentFrame and newFrame can be different in the case of moving points. Otherwise they are the same.
      bool fillAutomationPoint(
        QPainter& p, const QRect& rr, const QColor& currentColor, const QColor& nonCurrentColor, int pointRadius,
        const MusECore::AudioTrack* t, const MusECore::CtrlList* cl, unsigned int currentFrame, unsigned int newFrame,
        double value, bool discrete, bool fullSize);
      void drawAutomationText(QPainter& p, const QRect& r, MusECore::AudioTrack* track);
      void drawTopItem(QPainter& p, const QRect& rect, const QRegion& = QRegion());

      void checkAutomation(const QPoint& pointer);
      //    dir = 0     move in all directions
      //          1     move only horizontal
      //          2     move only vertical
      void processAutomationMovements(QPoint pos, int dir, bool rasterize);
      // Uses fast_log10() instead of log10().
      double normalizedValueFromRange(double in, const MusECore::CtrlList *cl) const;
      // Uses fast_log10() instead of log10().
      double normalizedValueToRange(double in, const MusECore::CtrlList *cl) const;
      // Uses log10() instead of fast_log10().
      double deltaNormalizedValueToRange(double in, double inDeltaNormalized, const MusECore::CtrlList *cl) const;
      // Given a frame, finds the corresponding item and returns its value, and returns
      //  the minimum and maximum frame that the given frame can be moved to.
      // Returns true on success, false if no item was found for the given frame.
      bool getMovementRange(
        const MusECore::CtrlList*, unsigned int frame, double* value, unsigned int* minPrevFrame,
        unsigned int* maxNextFrame, bool* maxNextFrameValid) const;
      void unselectAllAutomation(MusECore::Undo& undo) const;
      void selectAutomationInSelectedParts(MusECore::Undo* undo = nullptr) const;
      void deleteSelectedAutomation(MusECore::Undo& undo) const;
      void alignSelectedAutomation(MusECore::Undo& undo) const;
      void setSelectedAutomationMode(MusECore::Undo& undo, MusECore::CtrlList::Mode) const;
      void haveSelectedAutomationMode(bool* canDiscrete, bool* canInterpolate) const;
      // Returns true if successful.
      bool newAutomationVertex(QPoint inPos, MusECore::Undo& undo, bool snap = false);
      // The isCopy argument means whether to copy the items or just move them.
      // Returns true is anything was added to undo. False if not or error.
      bool commitAutomationChanges(MusECore::Undo& undo, bool isCopy);
      void showStatusTip(QMouseEvent *event) const;
      void setAutomationCurrentText(const MusECore::CtrlList *cl, double val);


   protected:
      virtual void drawCanvas(QPainter&, const QRect&, const QRegion& = QRegion());
      virtual void endMoveItems(const QPoint&, DragType, int dir, bool rasterize = true);

      void startMoving(const QPoint&, int dir, DragType, bool rasterize = true);
      //    dir = 0     move in all directions
      //          1     move only horizontal
      //          2     move only vertical
      void moveItems(const QPoint&, int dir = 0, bool rasterize = true);
      // Returns true if anything was selected.
      bool selectLasso(bool toggle, MusECore::Undo* undo = nullptr);
      void deselectAll(MusECore::Undo* undo = nullptr);
      void setCursor();

   signals:
      void timeChanged(unsigned);
      void tracklistChanged();
      void dclickPart(MusECore::Track*);
      void dropSongFile(const QString&);
      void dropMidiFile(const QString&);
      void setUsedTool(int);
      void trackChanged(MusECore::Track*);
      void selectTrackAbove();
      void selectTrackBelow();
      void editTrackNameSig();
      void muteSelectedTracks();
      void soloSelectedTracks();
      void volumeSelectedTracks(int);
      void panSelectedTracks(int);
      void curPartColorIndexChanged(int);

      void startEditor(MusECore::PartList*, int);

   private slots:
      void returnPressed();

   public:
      enum { CMD_DELETE,
             CMD_CUT_PART, CMD_COPY_PART, CMD_COPY_PART_IN_RANGE, CMD_PASTE_PART, CMD_PASTE_CLONE_PART,
             CMD_PASTE_PART_TO_TRACK, CMD_PASTE_CLONE_PART_TO_TRACK, CMD_PASTE_DIALOG, CMD_INSERT_EMPTYMEAS };

      PartCanvas(int* raster, QWidget* parent, int, int);
      virtual ~PartCanvas();
      void updateItems();
      void updateAudioAutomation();
      void cmd(int);
      void songIsClearing();
      void setRangeToSelection();
      int currentPartColorIndex() const;
      bool isSingleAudioAutomationSelection() const;
      int audioAutomationSelectionSize() const;
      bool audioAutomationItemsAreSelected() const;
      // Appends given tag list with item objects according to options. Avoids duplicate events or clone events.
      // Special: We 'abuse' a controller event's length, normally 0, to indicate visual item length.
      void tagItems(MusECore::TagEventList* tag_list, const MusECore::EventTagOptionsStruct& options) const;
      int automationPointRadius() const;
      void setAutomationPointRadius(int r);

   public slots:
      void redirKeypress(QKeyEvent* e) { keyPress(e); }
      // Redraws the track. CtrlId (unused so far) would be ignored if -1.
      void controllerChanged(
        const MusECore::Track *t, int ctrlId = -1,
        unsigned int frame = 0, MusECore::CtrlGUIMessage::Type type = MusECore::CtrlGUIMessage::PAINT_UPDATE);
      void setPartColor(int idx);
      void setCurrentColorIndex(int idx);
};

} // namespace MusEGui

#endif

