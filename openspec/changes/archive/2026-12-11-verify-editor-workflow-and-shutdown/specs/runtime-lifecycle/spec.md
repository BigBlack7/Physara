# Spec Delta

## MODIFIED Requirements

### Requirement: Separate event decisions from idle waiting

The product SHALL consume each successful input publication before choosing whether to continue. It SHALL handle the configured poll limit and an eligible exit decision before starting another UI frame or idle wait. Iconified or zero-pixel windows SHALL continue event, input cleanup and close processing while suspending normal UI frame construction. The idle wait for both renderable and suspended windows SHALL be a finite platform event wait. On recovery the editor SHALL consume current observations.

The product SHALL treat a native close request as an intent. A clean document can proceed to orderly exit. If the active document has unsaved changes, the editor SHALL retain the session and offer Save and Close, Discard and Cancel when its workspace can accept interaction. The pending intent SHALL allow eligible UI, file work and frame retirement to advance. Cancelling SHALL leave the active document, its current path, revisions and editing state available, and a later native close SHALL be eligible for a new decision.

Discard SHALL authorize close only for the confirmed active document and its current persisted-content revisions. Save and Close SHALL use the existing Save or Save As operation and authorize exit only after the matching operation successfully saves the still-current version of that document. Save failure, cancellation, replacement of the document or newer edits SHALL leave the editor running and expose the reason the pending close did not proceed. The poll limit and unrecoverable runtime failures SHALL retain their existing terminal behavior without initiating an interactive save.

#### Scenario: Consume a close request
- **WHEN** the product receives published native close intent for a clean document, or the editor authorizes a pending close for the current version
- **THEN** it chooses orderly exit at the decision boundary, starts no further rendering or idle wait and releases the window through explicit shutdown

#### Scenario: Cancel and request close again with unsaved edits
- **WHEN** a native window close reaches the editor with an unsaved document, the user cancels and later confirms Discard for the current document and revisions
- **THEN** the first request leaves the session and its edits, save baseline, path and history active and usable. The later request exits after orderly shutdown without writing the discarded edits

#### Scenario: Await the matching save before closing the window
- **WHEN** the user chooses Save and Close, and the save fails, is cancelled, or completes after the active document or its revisions change. The user later chooses Save and Close for the still-current document and that save succeeds
- **THEN** the first operation leaves the editor running with the actual file result and current document status. Only the second, matching success authorizes exit. The saved file can be opened in a later product session with its saved version

#### Scenario: Remain responsive while suspended
- **WHEN** the window is iconified or its framebuffer extent is zero and later recovers or receives close intent
- **THEN** event processing and interaction cleanup continue with finite waits, no replacement target is allocated or submitted, and a recovered UI frame uses current window facts. An unresolved close for unsaved changes remains available for a decision once the workspace can accept input

#### Scenario: Reach the configured poll limit
- **WHEN** the requested number of successful publications has been consumed
- **THEN** the product proceeds to shutdown without another UI frame or wait, and callbacks processed during earlier waits do not count as additional polls

### Requirement: Exit in ownership order with meaningful results

Normal close and poll-limit completion SHALL return status 0 after successful shutdown. Diagnostic creation, host or editor creation, required base UI initialization, unrecoverable runtime processing and explicit shutdown failures SHALL return status 1 with a bounded observable diagnostic. A recoverable frame failure SHALL be reported and resolved through the frame graph fallback or cancellation contract while event processing and retirement continue. That handled failure alone SHALL NOT force a process failure result. A Fatal graphics diagnostic or loss of reliable submission or completion ownership SHALL stop new rendering and enter controlled shutdown.

After exit is decided, new requests and publications SHALL stop before cancelling and joining document, asset, Shader and screenshot jobs. A file commit that already owns publication SHALL finish with its actual result. Late results SHALL have no authority to publish a document, instance, Shader generation, selection or new capture work into the closing session. Queries from accepted work SHALL retain their own identity and terminal status. Unavailable results SHALL carry no measured duration or mapped pixels.

On the owner thread the editor SHALL release its input adapter and session state before host shutdown, which SHALL precede diagnostic-owner destruction. Cleanup or diagnostic-output failure SHALL NOT replace an earlier operation's failure or falsely imply that acquired state was ready. Fatal severity SHALL NOT be interpreted as proof of native device loss. The actual backend health and completion facts SHALL govern shutdown. For a usable context, issued work SHALL retain native references and storage until reliable fence completion or permitted final-exit gathering. Native deletions SHALL complete before destroying that context. With a confirmed unavailable context or device, shutdown SHALL stop GL work and waiting on its tickets, release CPU-side owners, and allow the host to destroy the native environment. Neither branch SHALL synthesize submission or completion evidence. Repeating shutdown after teardown SHALL be safe.

#### Scenario: Complete normal shutdown
- **WHEN** a normal run exits and the same product is subsequently launched again
- **THEN** each process releases the editor callbacks before the host and diagnostics, and the later process can initialize normally

#### Scenario: Fail after startup has begun
- **WHEN** editor setup or another startup or unrecoverable runtime operation fails, including failure while reporting or cleaning up the original error
- **THEN** the product preserves the original failure, releases every acquired owner in dependency order and returns status 1

#### Scenario: Continue after a handled frame failure
- **WHEN** a running editor handles a graph failure through a successful safe UI frame or safe cancellation, later renders a valid normal frame and then receives normal close intent
- **THEN** input and retirement remain responsive across the failed iteration, no failed output is published, and successful shutdown returns status 0

#### Scenario: Preserve startup failure for a required font
- **WHEN** the required base font cannot be prepared or its initial upload cannot be recorded and accepted
- **THEN** fallback does not hide the startup failure or report the editor ready, outstanding work is retained for controlled shutdown, and the product returns status 1

#### Scenario: Stop after a fatal preparation result
- **WHEN** frame preparation reports Fatal after a presentation acquisition has been obtained
- **THEN** the product does not open a graphics list or start another fallback, releases CPU borrows and resolves the acquisition through legal shutdown ownership, and returns status 1 without waiting on a fabricated completion value

#### Scenario: Close while workers or accepted results are still outstanding
- **WHEN** the product authorizes exit while asset, document, Shader or screenshot work is active or ready to return and a real GPU readback or timing query is outstanding
- **THEN** workers finish or are cancelled and joined before their targets are destroyed. The closing session receives no late publication. The existing file commit boundary determines whether any pending write reached disk. GPU holds retire under the applicable backend protocol and outstanding statistics keep their accepted identities and actual terminal states

#### Scenario: Stop without reusing work whose fence cannot be trusted
- **WHEN** native fence creation fails for issued work or querying an accepted fence fails, and the owning GL context is still usable
- **THEN** the first error is retained, new submissions and affected storage reuse stop, and issued work is gathered on that context at final exit. A failed fence does not create a successful ticket or make an existing ticket appear normally complete. Referenced native resources are released only after safe gathering and before context destruction

#### Scenario: Close accepted work after a later presentation failure
- **WHEN** the normal scene submission has been accepted and a subsequent native window exchange fails
- **THEN** the accepted View and timing work retains its submission identity through shutdown. Any unresolved accepted timing record settles once without a duration, the failed swap is observable and the product exits with status 1

#### Scenario: Release the host after confirmed native device unavailability
- **WHEN** the native backend reports context loss or the owning context cannot be made available for final cleanup
- **THEN** shutdown preserves the primary error, stops using the unavailable GL context without waiting for its failed tickets, releases acquired CPU and native host ownership in dependency order, and exits with status 1
