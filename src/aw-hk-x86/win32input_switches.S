// Message dispatch in Win32Input::ProcessInputMsg (RVA 0x15e470).
// The two action switches share handlers. The other two switches classify
// the return value after the action, including messages with no action.
.section .wmsg,"dr"
.set image_base, 0x10000000

// Dispatch at 0x15e4c1, indexed by the selector for msg - 0xa2.
input_action_targets:                       // 0x15e7e4
    .long image_base + 0x15e683             // 0: release left button
    .long image_base + 0x15e6c6             // 1: release right button
    .long image_base + 0x15e6ee             // 2: release middle button
    .long image_base + 0x15e744             // 3: release X button
    .long image_base + 0x15e536             // 4: read raw input
    .long image_base + 0x15e4c8             // 5: key down
    .long image_base + 0x15e529             // 6: key up
    .long image_base + 0x15e641             // 7: character input
    .long image_base + 0x15e4f8             // 8: proceed to result dispatch
input_action_indices:                       // 0x15e808
    .byte 0, 8, 8                           // WM_NCLBUTTONUP, 0xa3..0xa4
    .byte 1, 8, 8                           // WM_NCRBUTTONUP, 0xa6..0xa7
    .byte 2, 8, 8, 8                        // WM_NCMBUTTONUP, 0xa9..0xab
    .byte 3                                 // WM_NCXBUTTONUP
    .fill 82, 1, 8                          // 0xad..0xfe
    .byte 4, 5, 6, 7                        // WM_INPUT, WM_KEYDOWN, WM_KEYUP, WM_CHAR
    .byte 8, 5, 6                           // WM_DEADCHAR, WM_SYSKEYDOWN, WM_SYSKEYUP

// Dispatch at 0x15e522. WM_MOUSEMOVE goes directly to the handled return.
key_result_targets:                         // 0x15e86c
    .long image_base + 0x15e7d5             // set handled flag, then return
    .long image_base + 0x15e7d7             // return with flag clear
key_result_indices:                         // 0x15e874
    .byte 0, 0, 0, 0                        // WM_INPUT through WM_CHAR
    .byte 1, 0, 0, 0                        // WM_DEADCHAR through WM_SYSCHAR

// Dispatch at 0x15e668. WM_LBUTTONDOWN goes directly to the handler for
// WM_LBUTTONDBLCLK, which checks the actual message before setting double-click.
mouse_action_targets:                       // 0x15e87c
    .long image_base + 0x15e683             // WM_LBUTTONUP
    .long image_base + 0x15e66f             // WM_LBUTTONDBLCLK
    .long image_base + 0x15e691             // WM_RBUTTONDOWN
    .long image_base + 0x15e6c6             // WM_RBUTTONUP
    .long image_base + 0x15e691             // WM_RBUTTONDBLCLK
    .long image_base + 0x15e6d4             // WM_MBUTTONDOWN
    .long image_base + 0x15e6ee             // WM_MBUTTONUP
    .long image_base + 0x15e6d4             // WM_MBUTTONDBLCLK
    .long image_base + 0x15e775             // WM_MOUSEWHEEL
    .long image_base + 0x15e6fc             // WM_XBUTTONDOWN
    .long image_base + 0x15e744             // WM_XBUTTONUP
    .long image_base + 0x15e6fc             // WM_XBUTTONDBLCLK

// Dispatch at 0x15e6bf. The byte load at 0x15e6b8 indexes msg - 0x201.
mouse_result_targets:                       // 0x15e8ac
    .long image_base + 0x15e7d5             // handled
mouse_result_indices:                       // 0x15e8b0
    .fill 13, 1, 0                          // WM_LBUTTONDOWN through WM_XBUTTONDBLCLK
