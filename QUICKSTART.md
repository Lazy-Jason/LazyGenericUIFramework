# Quick Start Guide - Lazy Generic UI Framework

Get up and running with the Lazy Generic UI Framework in 10 minutes!

---

## Step 1: Setup Gameplay Tags (2 minutes)

**Project Settings > Gameplay Tags > Manage Gameplay Tags**

Add these tags:
```
UI.Layer.Game
UI.Layer.Menu
UI.Layer.Modal

UI.Slot.HealthBar
UI.Slot.Weapon
UI.Slot.Reticle
```

---

## Step 2: Create Layer Definitions (3 minutes)

**Content Browser > Right Click > Miscellaneous > Data Asset > UILayerDefinition**

### DA_GameLayer
- LayerTag: `UI.Layer.Game`
- LayerName: "Game Layer"
- ZOrder: `100`
- InputMode: `Game And UI`
- MouseCaptureMode: `No Capture`
- bShowMouseCursor: `false`
- bBlocksLowerLayers: `false`

### DA_MenuLayer
- LayerTag: `UI.Layer.Menu`
- LayerName: "Menu Layer"
- ZOrder: `200`
- InputMode: `Menu`
- MouseCaptureMode: `No Capture`
- bShowMouseCursor: `true`
- bBlocksLowerLayers: `true`

---

## Step 3: Configure Plugin Settings (1 minute)

**Project Settings > Plugins > Lazy Generic UI Framework > UI Layer Settings**

- Add `DA_GameLayer` to UILayers array
- Add `DA_MenuLayer` to UILayers array
- Set `bAutoSortLayersByZOrder` to `true`
- Set `DefaultLayerTag` to `UI.Layer.Game`

---

## Step 4: Create Layout Widget (2 minutes)

**Create Blueprint Widget > Parent Class: UILayoutWidget**

Name: `WBP_GameLayout`

### Widget Hierarchy:
```
Canvas Panel (Root)
├─ UIExtensionPointWidget (Name: "HealthBarSlot")
│  └─ SlotTag: UI.Slot.HealthBar
│  └─ Position: Top-left corner
│
├─ UIExtensionPointWidget (Name: "WeaponSlot")
│  └─ SlotTag: UI.Slot.Weapon
│  └─ Position: Bottom-right corner
│
└─ UIExtensionPointWidget (Name: "ReticleSlot")
   └─ SlotTag: UI.Slot.Reticle
   └─ Position: Center
```

Compile and Save.

---

## Step 5: Create UI Policy (1 minute)

**Content Browser > Right Click > Miscellaneous > Data Asset > UILayoutPolicy**

Name: `DA_DefaultPlayerPolicy`

- PolicyName: "Default Player HUD"
- LayoutClass: `WBP_GameLayout`
- SlotMappings: (Leave empty for now - we'll add widgets later)

---

## Step 6: Create Game HUD (1 minute)

**Create Blueprint Widget > Parent Class: GameHud**

Name: `WBP_GameHud`

### Widget Hierarchy:
```
Canvas Panel (Root)
└─ Overlay (Name: "LayerContainer")
   └─ Set Anchors to Fill (0,0,1,1)
```

### Override Function:
1. **Override > GetLayerContainer**
2. Drag "LayerContainer" variable into graph
3. Connect to Return Node
4. Compile and Save

---

## Step 7: Apply HUD in Game (< 1 minute)

### Option A: In Game Mode Blueprint

**Event Graph**:
```
Event BeginPlay
└─ Create Widget (Class: WBP_GameHud)
   └─ Add to Viewport
      └─ Set Z-Order: 0
```

### Option B: In Player Controller

**Event Graph**:
```
Event BeginPlay
└─ Create Widget (Class: WBP_GameHud)
   └─ Add to Viewport (Owning Player: Self)
```

---

## Step 8: Apply Policy (< 1 minute)

### In Player Controller or Pawn

**Event Graph**:
```
Event BeginPlay
├─ Get Local Player
│  └─ Get Subsystem (UUILayoutManagerSubsystem)
│     └─ Apply Policy To Layer
│        ├─ Policy: DA_DefaultPlayerPolicy
│        ├─ Layer Tag: UI.Layer.Game
│        └─ Activate Auto Slots: true
```

---

## ✅ Verification

### Test Your Setup:

1. **Play in Editor**
2. **Open Output Log**
3. Look for these messages:
   ```
   LogUIManager: UI Manager Subsystem initialized
   LogUIManager: GameHud: NativeConstruct
   LogUIManager: Registered layer 'UI.Layer.Game'
   LogUIManager: Registered layer 'UI.Layer.Menu'
   LogUIManager: All layers ready! Broadcasting OnLayersReady event
   LogUILayoutManager: Layout Manager Subsystem initialized
   LogUILayoutManager: Applying policy 'Default Player HUD'
   LogUILayout: DiscoverExtensionPoints: found and registered 3 extension points
   ```

4. If you see these logs, **success!** 🎉

---

## Next Steps

### Add Your First Widget

**Create a simple health bar widget**: `WBP_HealthBar`

**Update DA_DefaultPlayerPolicy**:
- Add Slot Mapping:
  - SlotTag: `UI.Slot.HealthBar`
  - WidgetClass: `WBP_HealthBar`
  - bAutoActivate: ✓

**Play again** - your health bar should appear in the top-left!

### Dynamically Activate Slots

```
Get Local Player
└─ Get Subsystem (UUILayoutManagerSubsystem)
   └─ Activate Slot
      └─ Slot Tag: UI.Slot.Weapon
```

### Check Slot Status

```
Get Local Player
└─ Get Subsystem (UUILayoutManagerSubsystem)
   ├─ Is Slot Active (Slot Tag: UI.Slot.HealthBar)
   └─ Get Slot Widget (Slot Tag: UI.Slot.HealthBar)
```

---

## Common Issues

### "GetLayerContainer: Not implemented"
- Make sure you overrode `GetLayerContainer()` in WBP_GameHud Blueprint
- Verify it returns the Overlay widget reference

### "No extension point found for slot"
- Check SlotTag is set on UIExtensionPointWidget in layout
- Ensure layout widget extends UILayoutWidget
- Verify widget is compiled

### "Layers are not ready yet"
- Subscribe to `OnLayersReady` event before pushing widgets
- Or check `AreLayersReady()` before UI operations

---

## 🎓 Learn More

- Read the full [README.md](README.md) for advanced usage
- Study the example policies and layouts
- Explore the subsystems in C++

---

**Congratulations!** You now have a production-ready UI framework running in your project! 🚀
