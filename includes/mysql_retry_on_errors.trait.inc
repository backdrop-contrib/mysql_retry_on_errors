<?php

/**
 * @file
 * The logic which retries saving an entity.
 */

/**
 * Retries the entire save of an entity if the database reports a temporary problem, like a deadlock.
 * 
 * Backdrop saves an entity inside of a transaction. When there is a deadlock, the database undoes that entire
 * transaction, so retrying only the query which failed would lose everything saved before it. Here, we start the whole
 * save over instead.
 * 
 * Other modules may use this trait too, in any class which extends EntityDatabaseStorageController.
 */
trait MysqlRetryOnErrorsSaveTrait {
  
  /**
   * Overrides EntityDatabaseStorageController::save().
   */
  public function save(EntityInterface $entity) {
    
    // If we are already part of a larger transaction, then starting over only this save would lose the rest of it.
    // Whoever started the transaction has to start over.
    if (Database::getConnection()->inTransaction() || !$this->canRepeatSave($entity)) {
      return parent::save($entity);
    }
    
    $retry_settings = $this->getRetrySettings();
    $is_new = ($entity->isNew() || !$entity->id());
    
    // A failed save leaves its changes behind in the entity (IDs, a hashed password, etc), and in any objects within it.
    // So, we need a complete copy from before the first try. A plain "clone" would not copy the objects within it.
    $backup = NULL;
    if ($retry_settings['max_retries'] > 0) {
      try {
        $backup = serialize($entity);
      }
      catch (Throwable $t) {
        // The entity contains something which cannot be copied, so we will only get one try.
      }
    }
    
    try {
      return parent::save($entity);
    }
    catch (Exception $e) {
      $exception = $e;
    }
    
    $attempt = 0;
    
    while (TRUE) {
      $mysql_code = $this->getRetryErrorCode($exception, $retry_settings['retry_on_error_codes']);
      
      if ($backup === NULL || $mysql_code === NULL || $attempt >= $retry_settings['max_retries']) {
        throw $exception;
      }
      
      // Never create the same entity twice.
      if ($is_new && !$this->isSaveUndone($copy ?? $entity)) {
        throw $exception;
      }
      
      $attempt++;
      
      // Add small delay to avoid retry collisions
      $delay = mt_rand($retry_settings['min_delay'], $retry_settings['max_delay']);
      usleep($delay * 1000);
      
      watchdog('mysql_retry_on_errors', 'Saving @type @id failed due to transient error @code. Retrying the entire save (retry #@attempt of max @max_retries retries, after @delay ms delay).',
                                          array('@type' => $this->entityType,
                                                '@id' => $is_new ? '(new)' : $entity->id(),
                                                '@code' => $mysql_code,
                                                '@attempt' => $attempt,
                                                '@max_retries' => $retry_settings['max_retries'],
                                                '@delay' => $delay), WATCHDOG_WARNING);
      
      // Forget anything which was loaded during the failed save, since the database has undone it.
      $this->resetStaticCache();
      
      $copy = unserialize($backup);
      
      try {
        $return = parent::save($copy);
      }
      catch (Exception $e) {
        $exception = $e;
        continue;
      }
      
      // It worked. The code which called us still has the original entity, so give it the new values (the ID, for example).
      foreach (array_keys(get_object_vars($entity)) as $property) {
        if (!property_exists($copy, $property)) {
          unset($entity->$property);
        }
      }
      foreach (get_object_vars($copy) as $property => $value) {
        $entity->$property = $value;
      }
      
      return $return;
      
    } // while TRUE
    
  } // function save
  
  
  /**
   * Returns this module's settings from settings.php, with defaults for any which are missing.
   */
  protected function getRetrySettings() {
    $settings = settings_get('mysql_retry_on_errors', array());
    if (!is_array($settings)) {
      $settings = array();
    }
    
    // Only these errors are safe to retry. For example, after a lost connection we cannot know if the save went through.
    $safe_codes = array(1213, 1205, 1412);
    $codes = $settings['retry_on_error_codes'] ?? $safe_codes;
    
    // Regardless of settings, don't go over 2 seconds.
    $max_delay = max(0, min(2000, (int) ($settings['max_delay'] ?? 1000)));
    
    return array(
      'max_retries' => (int) ($settings['max_retries'] ?? 3),
      'retry_on_error_codes' => array_intersect($safe_codes, array_map('intval', (array) $codes)),
      'min_delay' => max(0, min($max_delay, (int) ($settings['min_delay'] ?? 100))),
      'max_delay' => $max_delay,
    );
  }
  
  
  /**
   * Finds the database error which made a save fail.
   * 
   * @return int|null
   *   The mysql/mariadb error code, or NULL if it is not one we should retry.
   */
  protected function getRetryErrorCode(Throwable $exception, array $codes) {
    
    // Backdrop wraps the database's exception in one of its own, more than once if one save happened within another.
    for ($e = $exception; $e; $e = $e->getPrevious()) {
      if (!($e instanceof PDOException) || !isset($e->errorInfo[1])) {
        continue;
      }
      
      $mysql_code = (int) $e->errorInfo[1];
      if (in_array($mysql_code, $codes, TRUE)) {
        return $mysql_code;
      }
      
      // If a save within our save had a deadlock, then Backdrop tries to go back to a savepoint which the database has
      // already thrown away. That error (1305) hides the original one.
      if ($mysql_code === 1305 && in_array(1213, $codes, TRUE) && strpos($e->getMessage(), 'SAVEPOINT') !== FALSE) {
        return $mysql_code;
      }
    }
    
    return NULL;
  }
  
  
  /**
   * Makes sure that a failed save of a new entity left nothing behind, so that we never create it twice.
   * 
   * This could happen if a module changes the structure of a table during the save, because MySQL then commits
   * everything up to that point.
   */
  protected function isSaveUndone(EntityInterface $entity) {
    if (!$entity->id()) {
      return TRUE;
    }
    
    try {
      return !db_select($this->entityInfo['base table'], 'base')
        ->fields('base', array($this->idKey))
        ->condition($this->idKey, $entity->id())
        ->execute()
        ->fetchField();
    }
    catch (Exception $e) {
      return FALSE;
    }
  }
  
  
  /**
   * Determines if this entity can be saved more than once.
   */
  protected function canRepeatSave(EntityInterface $entity) {
    return TRUE;
  }
  
}
