# DRS XR Framework: Design Goals

The DRS XR Framework is an (in development) cross-platform multiplayer XR framework and development API based upon the Unreal Engine. This is essentially a personal hobby project, building on the things I learned as a professional developer of enterprise XR applications. If it is of some use to people for their own projects, then so much the better. I am also using this project to explore ways in which AI can assist with system development and validation.

The following are the key design goals and development pillars followed by this project.

### XR (not VR)

The DRS framework targets XR simulations and experiences that include (but are not limited to) VR. The framework should support both VR and AR/passthrough. The framework should support both physical motion controllers and tracked hands.

### Cross-platform

The DRS framework should support as many devices, runtimes and XR vendor plugins as possible within a single build per platform (Windows, Android, Linux), and without compromising the feature set. It should not be necessary to have separate builds targeting different devices. Experiences based on the DRS framework should run in both tethered and standalone modes, and should also be operable without a headset.

### Multiplayer

The DRS framework should support active collaboration between users, responsive and glitch-free interactions even under high-latency conditions, handling for disconnection, reconnection and late-join.

### Flexibility

The DRS framework should not be limited to a specific domain. The technology should be generic and flexible enough that it can be applied to any target domain.

### Extensibility

The DRS Framework should provide a starting point that developers can build upon. To that end, it should be highly (and safely) customisable.

### Simplicity

The DRS framework should be well-documented and easy to understand and use. Creating basic content should be extremely straightforward, with the more advanced features easily discoverable.

### Scaleability (complexity)

The DRS framework should provide primitive units of functionality that can be composed into increasing layers of sophistication and complexity.

### Scaleability (performance)

The DRS framework should use minimal network accesses and expensive CPU operations to achieve its functionality and desired quality level. Options should be provided to distribute load over time.

### Validation

The DRS framework should provide test maps and validation tooling to support automated validation of the core functionalities. Human involvement should be required only for visual and immersive assessments.

### AI

The DRS framework is also a playground for AI-assistend development. Although all systems will be architected and ultimately signed off by humans, there are no restrictions on the use of AI in asset creation, code generation, optimisation and debugging.
