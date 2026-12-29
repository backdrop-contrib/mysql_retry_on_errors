<?php

/**
 * Saves users, and retries if there is a temporary database error.
 */
class MysqlRetryOnErrorsUserStorageController extends UserStorageController {
  use MysqlRetryOnErrorsSaveTrait;
  
  /**
   * Overrides MysqlRetryOnErrorsSaveTrait::canRepeatSave().
   * 
   * A newly uploaded picture is moved to its final location during the save. The database cannot undo that, so a second
   * try would not find the file.
   */
  protected function canRepeatSave(EntityInterface $entity) {
    $picture = !empty($entity->picture_upload) ? $entity->picture_upload : ($entity->picture ?? NULL);
    return !(is_object($picture) && empty($picture->status));
  }
  
}
