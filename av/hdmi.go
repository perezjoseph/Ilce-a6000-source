// Package av models documented Sony ILCE-6000 controls for offline testing.
package av

// HDMIOverlayPlan describes the application-level handling of an HDMI info setting.
type HDMIOverlayPlan uint8

const (
	// LeaveOverlayRouting requests no change from this policy.
	LeaveOverlayRouting HDMIOverlayPlan = iota
	// SuppressHDMIOverlayAndSelectPanel requests per-output suppression and panel selection.
	SuppressHDMIOverlayAndSelectPanel
)

// HDMIOverlay models the HDMI Info. Display Off branch described for Smart Remote Control.
// Selecting the panel leaves the panel overlay under its own control.
func HDMIOverlay(showInfo bool) HDMIOverlayPlan {
	if !showInfo {
		return SuppressHDMIOverlayAndSelectPanel
	}
	return LeaveOverlayRouting
}
